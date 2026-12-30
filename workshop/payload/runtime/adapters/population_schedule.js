function scheduleCheck(at,expected){
 const actual=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((v,i)=>actual[i]!==v))throw Error('Population schedule guard '+at);
}
function scheduleInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install before simulation');
 for(const g of cfg.guards)scheduleCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)scheduleCheck(base.add(s.site),s.before);
 const module=Module.load(cfg.native.path);
 if(typeof cfg.ordinary169!=='boolean'||typeof cfg.politics169!=='boolean'||new NativeFunction(module.getExportByName('configure169'),'uint',['pointer','uint'])(base,Number(cfg.ordinary169)+2*Number(cfg.politics169))!==1)throw Error('Schedule configuration');
 const tx=Memory.alloc(7*Process.pointerSize);
 ['InitializeCriticalSectionEx','EnterCriticalSection','LeaveCriticalSection','GetProcessHeap','HeapAlloc','HeapFree','GetCurrentThreadId'].forEach((name,i)=>tx.add(i*Process.pointerSize).writePointer(Module.getGlobalExportByName(name)));
 if(new NativeFunction(module.getExportByName('configure_transactions'),'uint',['pointer'])(tx)!==1)throw Error('Population transaction configuration');
 const size=Math.ceil(cfg.sites.length*32/Process.pageSize)*Process.pageSize;
 const relay=Memory.alloc(size,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const replacements=[];
 for(let i=0;i<cfg.sites.length;i++){
  const s=cfg.sites[i],prefix=s.context||[],entry=relay.add(i*32),slot=entry.add(prefix.length);
  if(prefix.length>18)throw Error('Population relay too large');
  if(prefix.length)entry.writeByteArray(prefix);
  slot.writeByteArray([0xff,0x25,0,0,0,0]);slot.add(6).writePointer(module.getExportByName(s.export));
  const at=base.add(s.site),d=entry.sub(at.add(5)).toInt32();
  if(!at.add(5).add(d).equals(entry))throw Error('Schedule displacement');
  replacements.push([s.opcode??s.before[0],d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255]);
 }
 Memory.protect(relay,size,'r-x');
 const written=[];
 try{
  cfg.sites.forEach((s,i)=>{
   const at=base.add(s.site);written.push({at,before:s.before});
   Memory.patchCode(at,5,p=>p.writeByteArray(replacements[i]));scheduleCheck(at,replacements[i]);
  });
 }catch(error){
  const failures=[];
  for(const s of written.reverse())try{Memory.patchCode(s.at,s.before.length,p=>p.writeByteArray(s.before));scheduleCheck(s.at,s.before);}catch(e){failures.push(String(e));}
  if(failures.length)throw Error(String(error)+'; rollback: '+failures.join('; '));
  throw error;
 }
 return {module,relay};
}
let scheduleKeep;
if(!cfg.fixture){
 if(Process.arch!=='x64')throw Error('Population schedule requires x64');
 scheduleKeep=scheduleInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length,recovery_only:cfg.ordinary169,demography_days:cfg.ordinary169?30:180,politics_jobs_days:cfg.ordinary169?null:90,faction_membership_days:cfg.politics169?null:360,ai_faction_membership:cfg.politics169,ai_ideology_transfer:true,ai_population_days:cfg.ordinary169?null:360,ai_budget_days:cfg.ordinary169?null:720};}};
}
