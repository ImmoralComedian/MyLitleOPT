function expiry172Check(p,bytes){
 const a=new Uint8Array(p.readByteArray(bytes.length));
 if(!bytes.every((v,i)=>a[i]===v))throw Error('expiry172 guard '+p);
}
function expiry172Install(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull() && world.add(0xa0).readU8()===1)throw Error('expiry172 requires startup');
 for(const part of cfg.guards)expiry172Check(base.add(part.rva),part.bytes);
 const mod=Module.load(cfg.native.path),entry=base.add(cfg.guards[0].rva);
 const target=mod.getExportByName('invoke172');
 const bind=new NativeFunction(mod.getExportByName('bind172'),'uint',['pointer','pointer']);
 let original;
 try{
  original=Interceptor.replaceFast(entry,target);
  if(bind(base,original)!==1)throw Error('expiry172 binding');
  Interceptor.flush();
 }catch(e){
  if(original)Interceptor.revert(entry);
  Interceptor.flush();
  expiry172Check(entry,cfg.guards[0].bytes);
  throw e;
 }
 return {mod,original};
}
let expiry172Keep;
if(!cfg.fixture){
 expiry172Keep=expiry172Install(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,sites:1,telemetry:false};}};
}
