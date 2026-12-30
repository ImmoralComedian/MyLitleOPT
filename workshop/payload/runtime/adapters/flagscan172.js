function flagscan172Check(p,bytes){
 const a=new Uint8Array(p.readByteArray(bytes.length));
 if(!bytes.every((v,i)=>a[i]===v))throw Error('flagscan172 guard '+p);
}
function flagscan172Install(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull() && world.add(0xa0).readU8()===1)throw Error('flagscan172 requires startup');
 for(const part of cfg.guards)flagscan172Check(base.add(part.rva),part.bytes);
 const mod=Module.load(cfg.native.path),entry=base.add(cfg.guards[0].rva);
 const target=mod.getExportByName('invoke172');
 const bind=new NativeFunction(mod.getExportByName('bind172'),'uint',['pointer','pointer']);
 let original;
 try{
  original=Interceptor.replaceFast(entry,target);
  if(bind(base,original)!==1)throw Error('flagscan172 binding');
  Interceptor.flush();
 }catch(e){
  if(original)Interceptor.revert(entry);
  Interceptor.flush();
  flagscan172Check(entry,cfg.guards[0].bytes);
  throw e;
 }
 return {mod,original};
}
let flagscan172Keep;
if(!cfg.fixture){
 flagscan172Keep=flagscan172Install(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,sites:1,telemetry:false};}};
}
