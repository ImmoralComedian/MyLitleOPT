function gateBytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function gateCheck(p,bytes){if(gateBytes(p,bytes.length).some((v,i)=>v!==bytes[i]))throw Error('Worker gate guard '+p);}
function gateRel(p,to){const d=to.sub(p.add(4)).toInt32();if(!p.add(4).add(d).equals(to))throw Error('Worker gate displacement');return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];}
let gateModule,gateKeep;
function gateNative(){
 if(!gateModule){
  const wait=Module.getGlobalExportByName('WaitOnAddress'),wake=Module.getGlobalExportByName('WakeByAddressAll');
  const module=Module.load(cfg.native.path);
  const configure=new NativeFunction(module.getExportByName('configure'),'uint',['pointer','pointer']);
  if(configure(wait,wake)!==1)throw Error('Worker gate configuration');
  gateModule=module;
 }
 return gateModule;
}
function gateRelays(base,module){
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x1d05de0),maxDistance:0x3fff0000});
 const replacements=cfg.sites.map((s,i)=>{
  const relay=page.add(i*16);relay.writeByteArray([0xff,0x25,0,0,0,0]);
  relay.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),code=[s.end?0xe8:0xe9,...gateRel(at.add(1),relay)];
  if(s.end)code.push(0xe9,...gateRel(at.add(6),base.add(s.end)));
  while(code.length<s.before.length)code.push(0x90);
  return code;
 });
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Worker relay protection');
 return {module,page,replacements};
}
function gateApply(base,replacements){
 const written=[];
 try{
  cfg.sites.forEach((s,i)=>{
   const at=base.add(s.site);written.push({at,before:s.before});
   Memory.patchCode(at,s.before.length,p=>p.writeByteArray(replacements[i]));gateCheck(at,replacements[i]);
  });
 }catch(error){
  const failures=[];
  for(const item of written.reverse()){
   try{Memory.patchCode(item.at,item.before.length,p=>p.writeByteArray(item.before));gateCheck(item.at,item.before);}
   catch(e){failures.push(String(e));}
  }
  if(failures.length)throw Error(String(error)+'; rollback: '+failures.join('; '));
  throw error;
 }
}
function gateInstall(base){
 if(!base.add(cfg.manager).readPointer().isNull())throw Error('Install worker gates before worker creation');
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install worker gates before simulation');
 for(const g of cfg.guards)gateCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)gateCheck(base.add(s.site),s.before);
 const prepared=gateRelays(base,gateNative());
 gateApply(base,prepared.replacements);return prepared;
}
if(!cfg.fixture){
 gateKeep=gateInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
