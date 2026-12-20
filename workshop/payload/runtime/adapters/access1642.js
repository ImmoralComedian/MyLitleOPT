function access1642Check(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Fleet guard '+p);
}
function access1642Relays(base,module){
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const page=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*32);const pre=s.prelude||[];if(pre.length)relay.writeByteArray(pre);const jump=relay.add(pre.length);jump.writeByteArray([0xff,0x25,0,0,0,0]);jump.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Fleet displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 if(!Memory.protect(page,size,'r-x'))throw Error('Fleet relay protection');
 return {page,patches};
}
function access1642Commit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));access1642Check(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse())try{write(p.at,5,m=>m.writeByteArray(p.before));access1642Check(p.at,p.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback '+failures.join('; '));
  throw error;
 }
}
function access1642Install(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install access1642 before simulation');
 for(const g of cfg.guards)access1642Check(base.add(g.rva),g.bytes);
 for(const t of cfg.types)if(!base.add(t.slot).readPointer().equals(base.add(t.target)))throw Error('Fleet ABI');
 if(cfg.sites.length!==1||cfg.sites.some((s,i)=>s.site!==0xd7f26b||s.export!=='access1642'||s.before.length!==5||s.prelude))
  throw Error('Fleet sites');
 for(const s of cfg.sites)access1642Check(base.add(s.site),s.before);
 const module=Module.load(cfg.native.path);
 if(new NativeFunction(module.getExportByName('configure1642'),'uint',['pointer'])(base)!==1)throw Error('Fleet configure');
 const {page,patches}=access1642Relays(base,module);
 const expected=[0x2dcc70,0x2e81f0,0x335410,0x30fe30,0x30f530];
 if(cfg.resets.length!==5||cfg.lifetime.length!==5||cfg.resets.some((x,i)=>x.rva!==expected[i]))throw Error('World lifecycle mismatch');
 const listeners=[];
 try{
  const reset=module.getExportByName('reset1642');
  for(const item of cfg.resets)listeners.push(Interceptor.attach(base.add(item.rva),{onEnter:reset}));
  access1642Commit(patches);
 }catch(e){
  for(const listener of listeners.reverse())listener.detach();
  throw e;
 }
 return {module,page,listeners};
}
let access1642Keep;
if(!cfg.fixture){
 access1642Keep=access1642Install(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
