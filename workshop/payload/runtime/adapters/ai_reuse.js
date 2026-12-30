function preparationCheck(p,expected){
 const actual=new Uint8Array(p.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Preparation guard '+p);
}
function preparationRelays(base,module){
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const page=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(i*32);const pre=s.prelude||[];if(pre.length)relay.writeByteArray(pre);const jump=relay.add(pre.length);jump.writeByteArray([0xff,0x25,0,0,0,0]);jump.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=relay.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(relay))throw Error('Preparation displacement');
  return {at,before:s.before,bytes:[0xe8,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]};
 });
 if(!Memory.protect(page,size,'r-x'))throw Error('Preparation relay protection');
 return {page,patches:patches.filter((_,i)=>!cfg.omit169.includes([0,55,55,55,0,56,56][i]))};
}
function preparationCommit(patches,write=Memory.patchCode){
 const applied=[];
 try{
  for(const p of patches){applied.push(p);write(p.at,5,m=>m.writeByteArray(p.bytes));preparationCheck(p.at,p.bytes);}
 }catch(error){
  const failures=[];
  for(const p of applied.reverse())try{write(p.at,5,m=>m.writeByteArray(p.before));preparationCheck(p.at,p.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback '+failures.join('; '));
  throw error;
 }
}
function preparationInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install preparation before simulation');
 for(const g of cfg.guards)preparationCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)preparationCheck(base.add(s.site),s.before);
 for(const e of [...cfg.unity123.entries,...cfg.campaign128.entries,...cfg.civilian129.entries])preparationCheck(base.add(e.rva),e.before);
 const module=Module.load(cfg.native.path),attempted=[],originals=[];
 if(!Number.isInteger(cfg.mask169)||cfg.mask169<0||cfg.mask169>=16||
    new NativeFunction(module.getExportByName('choices169'),'uint',['uint'])(cfg.mask169)!==1)
    throw Error('Invalid startup policy');
 if(new NativeFunction(module.getExportByName('configure'),'uint',['pointer','pointer'])(base,Module.getGlobalExportByName('GetCurrentThreadId'))!==1)throw Error('Preparation configure');
 const {page,patches}=preparationRelays(base,module);
 let bindings;
 try{
  for(const e of [...cfg.unity123.entries,...cfg.campaign128.entries,...cfg.civilian129.entries]){
   attempted.push(e);originals.push(Interceptor.replaceFast(base.add(e.rva),module.getExportByName(e.export)));
  }
  const heap=new NativeFunction(Module.getGlobalExportByName('GetProcessHeap'),'pointer',[])();
  const values=[...originals.slice(0,cfg.unity123.entries.length),heap,...['HeapAlloc','HeapFree','TlsGetValue','TlsSetValue','TlsAlloc'].map(n=>Module.getGlobalExportByName(n))];
  bindings=Memory.alloc(values.length*Process.pointerSize);
  values.forEach((v,i)=>bindings.add(i*Process.pointerSize).writePointer(v));
  if(new NativeFunction(module.getExportByName('unity_configure'),'uint',['pointer'])(bindings)!==1)throw Error('Unity configure');
  const campaignBindings=Memory.alloc(8);campaignBindings.writePointer(originals[cfg.unity123.entries.length]);
  if(new NativeFunction(module.getExportByName('campaign128_configure'),'uint',['pointer','uint'])(campaignBindings,1)!==1)throw Error('Campaign configure');
  const civ=originals.slice(cfg.unity123.entries.length+cfg.campaign128.entries.length),cb=Memory.alloc(civ.length*8);civ.forEach((v,i)=>cb.add(i*8).writePointer(v));
  if(new NativeFunction(module.getExportByName('civilian129_configure'),'uint',['pointer','uint'])(cb,civ.length)!==1)throw Error('Civilian configure');
  Interceptor.flush();preparationCommit(patches);
 }catch(error){
  const failures=[];
  for(const e of attempted.reverse())try{Interceptor.revert(base.add(e.rva));}catch(e){failures.push(String(e));}
  Interceptor.flush();
  for(const e of attempted)try{preparationCheck(base.add(e.rva),e.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; entry rollback '+failures.join('; '));
  throw error;
 }
 return {module,page,bindings,originals};
}
let preparationKeep;
if(!cfg.fixture){
 preparationKeep=preparationInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length+cfg.unity123.entries.length+cfg.campaign128.entries.length+cfg.civilian129.entries.length,civilian_monthly:false,civilian_period_days:1800,campaign_period_days:360,ai_unity_disabled:true};}};
}
