function monthCheck(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Preparation guard '+p);
}
function monthRelays(base,module){
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const page=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*32);const pre=s.prelude||[];if(pre.length)relay.writeByteArray(pre);const jump=relay.add(pre.length);jump.writeByteArray([0xff,0x25,0,0,0,0]);jump.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Preparation displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 if(!Memory.protect(page,size,'r-x'))throw Error('Preparation relay protection');
 return {page,patches};
}
function monthCommit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));monthCheck(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse())try{write(p.at,5,m=>m.writeByteArray(p.before));monthCheck(p.at,p.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback '+failures.join('; '));
  throw error;
 }
}

function monthInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Month adapter must run before simulation');
 const clock=Process.getModuleByName(cfg.clock),mod=Process.getModuleByName(cfg.module);
 const epochFn=clock.getExportByName('month173_epoch');
 if(!epochFn.equals(clock.base.add(cfg.epoch)))throw Error('Month lifecycle ABI');
 for(const [name,rva] of Object.entries(cfg.required))
  if(!mod.getExportByName(name).equals(mod.base.add(rva)))throw Error('Month adapter ABI '+name);
 for(const s of cfg.sites){
  monthCheck(base.add(s.site),s.before);
  if(s.before.length!==5||s.before[0]!==0xe8||s.site+5+base.add(s.site+1).readS32()!==s.to)
   throw Error('Month caller ABI');
 }
 const {page,patches}=cfg.sites.length?monthRelays(base,mod):{page:null,patches:[]};
 const entry=mod.getExportByName('month173_bind'),handle=Memory.alloc(8);
 const pin=new NativeFunction(Module.getGlobalExportByName('GetModuleHandleExW'),'int',['uint','pointer','pointer']);
 const submit=Module.getGlobalExportByName('TrySubmitThreadpoolCallback');
 for(const [address,owner] of [[epochFn,clock],[entry,mod]])
  if(!pin(5,address,handle)||!handle.readPointer().equals(owner.base))throw Error('Month module lifetime');
 const epoch=new NativeFunction(epochFn,'pointer',[])();
 if(epoch.isNull())throw Error('Missing world lifecycle');
 const bind=new NativeFunction(entry,'uint',['pointer','pointer','pointer','uint']);
 if(bind(base,epoch,submit,cfg.channel)!==173)throw Error('Month activation');
 monthCommit(patches);
 return {page,mod,clock};
}
let monthKeep;
if(!cfg.fixture){
 monthKeep=monthInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,channel:cfg.channel,sites:cfg.sites.length,telemetry:false};}};
}
