function shipload172Check(p,bytes){
 const a=new Uint8Array(p.readByteArray(bytes.length));
 if(!bytes.every((v,i)=>a[i]===v))throw Error('shipload172 guard '+p);
}
function shipload172Install(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull() && world.add(0xa0).readU8()===1)throw Error('shipload172 requires startup');
 for(const part of cfg.guards)shipload172Check(base.add(part.rva),part.bytes);
 const mod=Module.load(cfg.native.path),entry=base.add(cfg.guards[0].rva);
 const target=mod.getExportByName('invoke172');
 const bind=new NativeFunction(mod.getExportByName('bind172'),'uint',['pointer','pointer']);
 let original;
 try{
  original=Interceptor.replaceFast(entry,target);
  if(bind(base,original)!==1)throw Error('shipload172 binding');
  Interceptor.flush();
 }catch(e){
  if(original)Interceptor.revert(entry);
  Interceptor.flush();
  shipload172Check(entry,cfg.guards[0].bytes);
  throw e;
 }
 return {mod,original};
}
let shipload172Keep;
if(!cfg.fixture){
 shipload172Keep=shipload172Install(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,sites:1,telemetry:false};}};
}
