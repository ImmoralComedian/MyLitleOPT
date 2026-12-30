const combatFailed=[];
const battle125Keep={attempted:[],originals:[],binding:null};
function combatCheck(at,expected){
 const actual=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Combat guard '+at);
}
function combatModules(base,load){
 const modules={},bindings=[];
 for(const phase of cfg.phases){
  const module=load(cfg.natives[phase].path),rvas=cfg.bindings[phase];
  const size=8+8*rvas.length,binding=Memory.alloc(size);
  binding.writeU32(1);binding.add(4).writeU32(size);
  rvas.forEach((rva,i)=>binding.add(8+i*8).writePointer(base.add(rva)));
  if(new NativeFunction(module.getExportByName('configure'),'uint',['pointer'])(binding)!==1)
   throw Error('Combat configuration '+phase);
  bindings.push(binding);modules[phase]=module;
 }
 return {modules,bindings};
}
function combatCall(at,target){
 const from=at.add(5),delta=target.sub(from).toInt32();
 if(!from.add(delta).equals(target))throw Error('Combat branch range');
 return [0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255];
}
function combatPrepare(base,loaded){
 const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.sites[0].rva),maxDistance:0x3fff0000});
 const relays=new Map();
 const patches=cfg.sites.map(s=>{
  const key=s.phase+':'+s.export;
  if(!relays.has(key)){
   const relay=page.add(relays.size*16);
   relay.writeByteArray([0xff,0x25,0,0,0,0]);
   relay.add(6).writePointer(loaded.modules[s.phase].getExportByName(s.export));
   relays.set(key,relay);
  }
  const at=base.add(s.rva);
  return {at,before:s.before,after:combatCall(at,relays.get(key))};
 });
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Combat page protection');
 return {page,loaded,relays,patches};
}
function combatRestore(applied,write){
 const failures=[];
 for(const p of applied.slice().reverse()){
  try{write(p.at,5,m=>m.writeByteArray(p.before));combatCheck(p.at,p.before);}
  catch(error){failures.push(String(error));}
 }
 if(failures.length)throw Error('Combat rollback incomplete: '+failures.join('; '));
}
function combatCommit(prepared,write=Memory.patchCode){
 const applied=[];combatFailed.push(prepared);
 try{
  if(!cfg.omit169.includes(65))for(const p of prepared.patches){
   applied.push(p);write(p.at,5,m=>m.writeByteArray(p.after));combatCheck(p.at,p.after);
  }
 }catch(error){
  combatRestore(applied,write);combatFailed.pop();throw error;
 }
 combatFailed.pop();return prepared;
}
function combatInstall(base,load=Module.load,write=Memory.patchCode){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install combat before simulation');
 for(const guard of [...cfg.guards,...cfg.statistical125.guards,...cfg.statistical125.entries.map(e=>({rva:e.rva,bytes:e.before}))])combatCheck(base.add(guard.rva),guard.bytes);
 for(const site of cfg.sites)combatCheck(base.add(site.rva),site.before);
 const prepared=combatPrepare(base,combatModules(base,load));
 try{
  const module=prepared.loaded.modules.combat_snapshot;
 if(!Number.isInteger(cfg.mask169)||cfg.mask169<0||cfg.mask169>=8||
    new NativeFunction(module.getExportByName('choices169'),'uint',['uint'])(cfg.mask169)!==1)
    throw Error('Invalid startup policy');
  for(const entry of cfg.statistical125.entries){
   battle125Keep.attempted.push(entry.rva);
   battle125Keep.originals.push(Interceptor.replaceFast(base.add(entry.rva),module.getExportByName(entry.export)));
  }
  battle125Keep.binding=Memory.alloc(5*8);
  battle125Keep.originals.forEach((p,i)=>battle125Keep.binding.add(i*8).writePointer(p));
  if(new NativeFunction(module.getExportByName('battle125_configure'),'uint',['pointer','pointer','uint'])(base,battle125Keep.binding,5)!==1)throw Error('Statistical battle configuration');
  return combatCommit(prepared,write);
 }catch(error){
  const failures=[];
  for(const rva of battle125Keep.attempted.slice().reverse()){
   try{Interceptor.revert(base.add(rva));}catch(e){failures.push(String(e));}
  }
  if(failures.length)throw Error('Statistical battle rollback incomplete: '+failures.join('; '));
  throw error;
 }
}
let combatKeep;
if(!cfg.fixture){
 combatKeep=combatInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:9,phases:cfg.phases,ai_statistical_space:true,ai_statistical_ground:true,ai_instant_space:true,ai_instant_ground:true};}};
}
