function cooldowns165Check(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Fleet guard '+p);
}
function cooldowns165Relays(base,module){
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const page=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*32);const pre=s.prelude||[];if(pre.length)relay.writeByteArray(pre);const jump=relay.add(pre.length);jump.writeByteArray([0xff,0x25,0,0,0,0]);jump.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Fleet displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255,0xeb,0x67,0x90,0x90,0x90,0x90,0x90]};
 });
 if(!Memory.protect(page,size,'r-x'))throw Error('Fleet relay protection');
 return {page,patches};
}
function cooldowns165Commit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,p.before.length,m=>m.writeByteArray(p.bytes));cooldowns165Check(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse())try{write(p.at,p.before.length,m=>m.writeByteArray(p.before));cooldowns165Check(p.at,p.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback '+failures.join('; '));
  throw error;
 }
}
function cooldowns165Install(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install cooldowns165 before simulation');
 for(const g of cfg.guards)cooldowns165Check(base.add(g.rva),g.bytes);
 for(const t of cfg.types)if(!base.add(t.slot).readPointer().equals(base.add(t.target)))throw Error('Fleet ABI');
 const expectedSites=[[14387233,"cooldowns165"]];
 if(cfg.sites.length!==expectedSites.length||cfg.sites.some((s,i)=>s.site!==expectedSites[i][0]||s.export!==expectedSites[i][1]||s.before.length!==12||!Array.isArray(s.prelude)||s.prelude.join(',')!=='72,137,250'))
  throw Error('Fleet sites');
 for(const s of cfg.sites)cooldowns165Check(base.add(s.site),s.before);
 const module=Module.load(cfg.native.path);
 if(new NativeFunction(module.getExportByName('configure165'),'uint',['pointer'])(base)!==1)throw Error('Fleet configure');
 const {page,patches}=cooldowns165Relays(base,module);
 cooldowns165Commit(patches);
 return {module,page};
}
let cooldowns165Keep;
if(!cfg.fixture){
 cooldowns165Keep=cooldowns165Install(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
