function atlas164Check(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Index guard '+p);
}
function atlas164Relays(base,module){
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const page=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*32);const pre=s.prelude||[];if(pre.length)relay.writeByteArray(pre);const jump=relay.add(pre.length);jump.writeByteArray([0xff,0x25,0,0,0,0]);jump.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Index displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 if(!Memory.protect(page,size,'r-x'))throw Error('Index relay protection');
 return {page,patches};
}
function atlas164Commit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));atlas164Check(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse())try{write(p.at,5,m=>m.writeByteArray(p.before));atlas164Check(p.at,p.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback '+failures.join('; '));
  throw error;
 }
}
function atlas164Install(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install atlas164 before simulation');
 for(const g of cfg.guards)atlas164Check(base.add(g.rva),g.bytes);
 for(const t of cfg.types)if(!base.add(t.slot).readPointer().equals(base.add(t.target)))throw Error('Index ABI');
 if(cfg.sites.length!==3||cfg.sites.some((s,i)=>s.site!==[0x2f09ba,0x3a6c47,0x2ef8bb][i]||s.export!==['prepare163','prepare163','dispatch164'][i]||s.before.length!==5||s.prelude))
  throw Error('Index sites');
 for(const s of cfg.sites)atlas164Check(base.add(s.site),s.before);
 const module=Module.load(cfg.native.path);
 if(new NativeFunction(module.getExportByName('configure1641'),'uint',['pointer'])(base)!==1)throw Error('Index configure');
 const {page,patches}=atlas164Relays(base,module);
 atlas164Commit(patches);
 return {module,page};
}
let atlas164Keep;
if(!cfg.fixture){
 atlas164Keep=atlas164Install(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
