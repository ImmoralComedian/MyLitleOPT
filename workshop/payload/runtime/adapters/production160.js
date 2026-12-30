function preparationCheck(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Preparation guard '+p);
}
function preparationRelays(base,module){
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const page=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*32);const pre=s.prelude||[];if(pre.length)relay.writeByteArray(pre);const jump=relay.add(pre.length);jump.writeByteArray([0xff,0x25,0,0,0,0]);jump.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Preparation displacement');
  return {at,before:s.before,bytes:[s.opcode,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 if(!Memory.protect(page,size,'r-x'))throw Error('Preparation relay protection');
 return {page,patches};
}
function preparationCommit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));preparationCheck(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse())try{write(p.at,5,m=>m.writeByteArray(p.before));preparationCheck(p.at,p.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback '+failures.join('; '));
  throw error;
 }
}
function preparationInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install preparation before simulation');
 for(const g of cfg.guards)preparationCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)preparationCheck(base.add(s.site),s.before);
 for(const [table,methods] of cfg.types){
  for(let i=0;i<methods.length;i++){
   if(!base.add(table+8*i).readPointer().equals(base.add(methods[i])))throw Error('Production method table');
  }
 }
 const module=Module.load(cfg.native.path);
 if(cfg.days!==360||cfg.namedResources.join(',')!=='energy,minerals,food,consumer_goods,alloys,volatile_motes,exotic_gases,rare_crystals,sr_living_metal,sr_zro,sr_dark_matter,nanites,unity'||cfg.grantMonth!==1||cfg.groups.length!==23||cfg.sites.length!==69)throw Error('Production contract');
 const raw=Memory.alloc(16*cfg.groups.length);
 for(let i=0;i<cfg.groups.length;i++){
  const group=cfg.groups[i];
  for(let k=0;k<3;k++){
   const s=cfg.sites[3*i+k], dest=k?group.producer:group.phase;
   if(s.opcode!==(k?0xe8:0xe9)||s.before[0]!==s.opcode||s.target!==dest||
      s.export!=='production160_'+(k?'object':'phase')+i||
      s.site+5+base.add(s.site+1).readS32()!==dest)throw Error('Production ABI');
  }
  raw.add(16*i).writePointer(base.add(group.phase));
  raw.add(16*i+8).writePointer(base.add(group.producer));
 }
 // The pool may finish after a campaign has closed. Keep its code valid for
 // the process lifetime even if the script is later detached.
 const entry=module.getExportByName('production160_configure'), handle=Memory.alloc(8);
 const pin=new NativeFunction(Module.getGlobalExportByName('GetModuleHandleExW'),'int',['uint','pointer','pointer']);
 const submit=Module.getGlobalExportByName('TrySubmitThreadpoolCallback');
 if(!pin(5,entry,handle)||!handle.readPointer().equals(module.base))throw Error('Production lifetime');
 if(new NativeFunction(entry,'uint',['pointer','pointer','pointer','uint'])(base,raw,submit,23)!==1)
  throw Error('Production needs active world lifecycle');
 const {page,patches}=preparationRelays(base,module);
 preparationCommit(patches);
 return {module,page};
}
let preparationKeep;
if(!cfg.fixture){
 preparationKeep=preparationInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
