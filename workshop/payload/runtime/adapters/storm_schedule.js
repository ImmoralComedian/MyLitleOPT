function stormCheck(at,expected){
 const actual=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((v,i)=>actual[i]!==v))throw Error('Storm schedule guard '+at);
}
function stormInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install before simulation');
 for(const g of cfg.guards)stormCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)stormCheck(base.add(s.site),s.before);
 const module=Module.load(cfg.native.path);
 if(new NativeFunction(module.getExportByName('configure'),'uint',['pointer'])(base)!==1)throw Error('Storm configuration');
 const relay=Memory.alloc(Process.pageSize,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 for(let i=0;i<cfg.sites.length;i++){
  const slot=relay.add(i*16);slot.writeByteArray([0xff,0x25,0,0,0,0]);slot.add(6).writePointer(module.getExportByName(cfg.sites[i].export));
 }
 Memory.protect(relay,Process.pageSize,'r-x');
 for(let i=0;i<cfg.sites.length;i++){
  const at=base.add(cfg.sites[i].site),to=relay.add(i*16),d=to.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(to))throw Error('Storm relay displacement');
  const bytes=[cfg.sites[i].opcode,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
  Memory.patchCode(at,5,p=>p.writeByteArray(bytes));stormCheck(at,bytes);
 }
 return {module,relay};
}
let stormKeep;
if(!cfg.fixture){
 if(Process.arch!=='x64')throw Error('Storm schedule requires x64');
 stormKeep=stormInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length,storm_days:360,daily_motion:true};}};
}

