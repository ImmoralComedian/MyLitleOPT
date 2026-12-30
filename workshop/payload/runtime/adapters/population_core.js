function populationCheck(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Population core guard '+p);
}
function populationRelays(base,modules,protect=Memory.protect){
 const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*16);relay.writeByteArray([0xff,0x25,0,0,0,0]);
  relay.add(6).writePointer(modules[s.native].getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Population core displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 if(!protect(page,Process.pageSize,'r-x'))throw Error('Population core relay protection');
 return {page,patches};
}
function populationCommit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));populationCheck(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse()){
   try{write(p.at,5,m=>m.writeByteArray(p.before));populationCheck(p.at,p.before);}
   catch(restoreError){failures.push(String(restoreError));}
  }
  if(failures.length)throw Error('Population core rollback incomplete: '+failures.join('; ')+'; '+error);
  throw error;
 }
}
function populationInstall(base,load=Module.load){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install population core before simulation');
 for(const g of cfg.guards)populationCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)populationCheck(base.add(s.site),s.before);
 const modules={};
 for(const name of cfg.phases){
  const module=load(cfg.natives[name].path);
  if(new NativeFunction(module.getExportByName('configure'),'uint',['pointer'])(base)!==1)throw Error('Population core configure '+name);
  modules[name]=module;
 }
 const {page,patches}=populationRelays(base,modules);
 populationCommit(patches.filter((_,i)=>!cfg.omit169.includes(cfg.sites[i].export==='competition'?29:28)));
 return {modules,page};
}
let populationKeep;
if(!cfg.fixture){
 populationKeep=populationInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
