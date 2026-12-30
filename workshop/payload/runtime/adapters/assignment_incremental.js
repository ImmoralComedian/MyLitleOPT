function preparationCheck(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Preparation guard '+p);
}
function preparationRelays(base,module){
 const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*16);relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Preparation displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 Memory.protect(page,Process.pageSize,'r-x');
 return {page,patches};
}
function preparationCommit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));preparationCheck(p.at,p.bytes);}
 }catch(error){
  for(const p of applied.reverse())write(p.at,5,m=>m.writeByteArray(p.before));
  throw error;
 }
}
function preparationInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install preparation before simulation');
 for(const g of cfg.guards)preparationCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)preparationCheck(base.add(s.site),s.before);
 const module=Module.load(cfg.native.path);
 if(new NativeFunction(module.getExportByName('configure'),'uint',['pointer'])(base)!==1)throw Error('Preparation configure');
 const {page,patches}=preparationRelays(base,module);

 if(cfg.sites.map(s=>s.export).join(',')!=='assign_group,scope_species,scope_species,scope_species,scope_country,scope_country,scope_country')
   throw Error('Assignment selection contract');
 const selected=patches.filter((_,i)=>!cfg.omit169.includes(cfg.sites[i].export==='assign_group'?32:30));
 preparationCommit(selected);
 return {module,page};
}
let preparationKeep;
if(!cfg.fixture){
 preparationKeep=preparationInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
