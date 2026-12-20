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
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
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
   if(!base.add(table+8*i).readPointer().equals(base.add(methods[i])))throw Error('Calendar layout');
  }
 }
 const module=Module.load(cfg.native.path);
 for(const s of cfg.sites)if(s.before[0]!==0xe8||s.target!==cfg.original||
  s.site+5+base.add(s.site+1).readS32()!==cfg.original)throw Error('Calendar call mismatch');
 if(new NativeFunction(module.getExportByName(cfg.configure),'uint',['pointer','pointer'])(base,base.add(cfg.original))!==1)
  throw Error('Calendar lifecycle missing');
 const {page,patches}=preparationRelays(base,module);
 preparationCommit(patches);
 return {module,page};
}
let preparationKeep;
if(!cfg.fixture){
 preparationKeep=preparationInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
