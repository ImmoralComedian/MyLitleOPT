if(Process.arch!=='x64')throw new Error('Windows x64 required');
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,b){if(bytes(p,b.length).some((v,i)=>v!==b[i]))throw new Error('Code mismatch '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
function le32(n){return [n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];}
function call(from,to){const d=to.sub(from.add(5)).toInt32();if(!from.add(5).add(d).equals(to))throw new Error('CALL out of range');return [0xe8,...le32(d)];}
function relay(near,target){const p=Memory.alloc(Process.pageSize,{near,maxDistance:0x7fff0000});p.writeByteArray([0xff,0x25,0,0,0,0]);p.add(6).writePointer(target);Memory.protect(p,Process.pageSize,'r-x');return p;}
function loopPatch(site,target){
 // R13 actor, RDI owner, R15W existing flags. Preserve zero-extension semantics.
 const code=[0x48,0x8b,0xd7,0x49,0x8b,0xcd,...call(site.add(6),target),
  0x66,0x85,0xc0,0x74,4,0x45,0x0f,0xb7,0xff,0x66,0x44,0x0b,0xf8,
  0xbb,6,0,0,0];return [...code,...Array(38-code.length).fill(0x90)];
}
const base=cfg.smoke?ptr(0):Process.getModuleByName('stellaris.exe').base,storage=Memory.alloc(1048576);
const gameSlot=cfg.smoke?Memory.alloc(8):base.add(0x3359b98),originalRefresh=Memory.alloc(8),originalPermission=Memory.alloc(8),lock=Memory.alloc(40);
new NativeFunction(Module.getGlobalExportByName('InitializeCriticalSection'),'void',['pointer'])(lock);
const symbols={state:storage,game_state_slot:gameSlot,original_refresh_slot:originalRefresh,original_permission_slot:originalPermission,registry_lock:lock};
for(const name of ['GetCurrentThreadId','EnterCriticalSection','LeaveCriticalSection'])symbols[name]=Module.getGlobalExportByName(name);
const publishLeaf=Memory.alloc(Process.pageSize);
publishLeaf.writeByteArray([0x48,0x87,0x11,0xc3]);Memory.protect(publishLeaf,Process.pageSize,'r-x');symbols.publish_slot=publishLeaf;
let cm,nativeModule=null,nativeInfo=null;
if(cfg.native){
 nativeModule=Module.load(cfg.native.path);cm={};
 for(const exp of nativeModule.enumerateExports())if(exp.type==='function')cm[exp.name]=exp.address;
 const values=Memory.alloc(cfg.native.symbols.length*Process.pointerSize);
 cfg.native.symbols.forEach((name,i)=>values.add(i*Process.pointerSize).writePointer(symbols[name]));
 const bind=new NativeFunction(cm.native_bind,'uint',['pointer','uint']);
 if(bind(values,cfg.native.symbols.length)!==1)throw new Error('Native symbol binding failed');
 const lookup=new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer']);
 const imageBase=Memory.alloc(8),unwind={};
 for(const name of ['refresh','access_mask']){
  const entry=lookup(cm[name],imageBase,ptr(0));
  if(entry.isNull()||!imageBase.readPointer().equals(nativeModule.base))throw new Error('Missing Windows unwind entry '+name);
  unwind[name]={begin_rva:entry.readU32(),end_rva:entry.add(4).readU32(),unwind_rva:entry.add(8).readU32()};
 }
 nativeInfo={backend:'clang_O2_dll',dll_sha256:cfg.native.dll_sha256,compiler_version:cfg.native.compiler_version,build_key:cfg.native.build_key,
  compiler_cleanup:cfg.native.cleanup,pe:cfg.native.binary,windows_unwind:unwind,retained_until_process_exit:true};
}else cm=new CModule(cfg.source,symbols);
const fn=(name,ret,args=[])=>new NativeFunction(cm[name],ret,args);
const stateSize=fn('state_size','uint')();if(stateSize>1048576)throw new Error('Cache state too large');
const configure=fn('configure','void',['uint','uint','uint']),tid=fn('thread_id','uint',['uint']),metric=fn('metric','double',['uint','uint']),summary=fn('summary','uint',['uint']);
const registryMetric=fn('registry_metric','double'),probes=fn('directory_probes','uint',['uint']);
const names=['refreshes','active_refreshes','mask_calls','cache_hits','cache_misses','fast_masks','audited_masks','mismatches','outside_scope','disabled_masks','state_changed','nested_refreshes','collisions','original_permission_calls'];
function report(){const totals={},threads=[];names.forEach(n=>totals[n]=0);for(let i=0;i<32;i++){const id=tid(i);if(!id)continue;const row={tid:id};if(cfg.fast)row.directory_probes=probes(i);names.forEach((n,k)=>{row[n]=metric(i,k);totals[n]+=row[n];});threads.push(row);}
 return {...totals,avoided_permission_calls:totals.fast_masks*6,threads,disabled_on_mismatch:summary(0),first_actor:summary(1),first_owner:summary(2),first_expected:summary(3),first_actual:summary(4),no_slot_refreshes:summary(5),
 lookup_mode:cfg.fast?'tid_hash_directory':'linear_registry',audit_mode:cfg.fast?'countdown':'modulo',registry_slow_paths:cfg.fast?registryMetric():null,
 native_build:nativeInfo};}
const keepAlive=[];
if(cfg.smoke){
 const world=Memory.alloc(256),innerSlot=Memory.alloc(8),outerSlot=Memory.alloc(8),ownerList=Memory.alloc(64),nestedSlot=Memory.alloc(8),aliasSlot=Memory.alloc(8),startGate=Memory.alloc(4);
 gameSlot.writePointer(world);world.add(0xa0).writeU8(1);const hours=43800000+2200*360*24;world.add(0xc0).writeU32(hours);
 const actors=Array.from({length:10},()=>Memory.alloc(128)),owners=Array.from({length:9},()=>Memory.alloc(128));
 function initActor(a,id,mode=0,flags=0x55){a.writeByteArray(Array(128).fill(0));a.add(32).writeU32(id);a.add(36).writeU32(id&1);a.add(40).writeU32(mode);a.add(44).writeU32(48);a.add(48).writeU32(flags);}
 function initOwners(){owners.forEach((o,i)=>{o.writeByteArray(Array(128).fill(0));o.add(32).writeU32(i+1);o.add(36).writeU32(i&1);if(i<8)ownerList.add(i*8).writePointer(o);});owners[8].add(32).writeU32(1);owners[8].add(36).writeU32(1);}
 initOwners();actors.forEach((a,i)=>initActor(a,100+i));nestedSlot.writePointer(actors[9]);aliasSlot.writePointer(owners[8]);
 const fake=new CModule(cfg.harness,{inner_fn:innerSlot,outer_hook:outerSlot,owners:ownerList,nested_actor:nestedSlot,alias_owner:aliasSlot,test_world_slot:gameSlot,start_gate:startGate,Sleep:Module.getGlobalExportByName('Sleep')});
 originalRefresh.writePointer(fake.rebuild);originalPermission.writePointer(fake.predicate);outerSlot.writePointer(cm.refresh);
 // Carrier uses the same nonvolatile registers and 33-byte inner loop shape as the game.
 const inner=Memory.alloc(Process.pageSize),prefix=[0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x28,0x48,0x8b,0xe9,0x48,0x8b,0xfa,0x41,0x8b,0xf0,0x33,0xdb];
 const loop=inner.add(prefix.length),predRelay=relay(loop,fake.predicate),maskRelay=relay(loop,cm.access_mask);
 const originalLoop=[0x4c,0x8b,0xc7,0x8b,0xd3,0x48,0x8b,0xcd,...call(loop.add(8),predRelay),0x84,0xc0,0x74,9,0x0f,0xb7,0xf6,0x8d,0x4b,8,0x0f,0xab,0xce,0xff,0xc3,0x83,0xfb,6,0x7c,0xdf];
 if(originalLoop.length!==33)throw new Error('Wrong loop size');
 inner.writeByteArray([...prefix,...originalLoop,0x0f,0xb7,0xc6,0x48,0x83,0xc4,0x28,0x5b,0x5e,0x5f,0x5d,0xc3]);Memory.protect(inner,Process.pageSize,'r-x');innerSlot.writePointer(inner);
 const outer=Memory.alloc(Process.pageSize),outerOriginalRelay=relay(outer,fake.rebuild),outerNewRelay=relay(outer,cm.refresh);
 const savedCall=call(outer.add(4),outerOriginalRelay);outer.writeByteArray([0x48,0x83,0xec,0x28,...savedCall,0x48,0x83,0xc4,0x28,0xc3]);Memory.protect(outer,Process.pageSize,'r-x');
 const invoke=new NativeFunction(outer,'void',['pointer']),directInner=new NativeFunction(inner,'uint16',['pointer','pointer','uint']);
 let cases=0;
 for(const flags of [0,0x55,0x8405,0xffff]){initActor(actors[0],100,0,flags);invoke(actors[0]);if(actors[0].add(56).readU32())throw new Error('Original loop fixture failed');cases++;}
 const replacement=loopPatch(loop,maskRelay);write(loop,replacement);write(outer.add(4),call(outer.add(4),outerNewRelay));
 const reset=fn('smoke_reset','void');
 function test(mode=0,{enabled=true,wrap=false,flags=0x55,collision=false}={}){
  reset();configure(enabled?1:0,64,31);initOwners();initActor(actors[0],100,mode,flags);initActor(actors[9],109);world.add(0xc0).writeU32(hours);
  if(collision)owners[1].add(32).writeU32(257);
  if(wrap)fn('smoke_epoch_wrap','void')();invoke(actors[0]);
  if(actors[0].add(56).readU32()||actors[9].add(56).readU32())throw new Error('Mask/initial bits mismatch mode '+mode);
  const r=report();cases++;return r;
 }
 for(const flags of [0,0x55,0x8405,0xffff])test(0,{flags});
 const standard=test();if(!standard.audited_masks||standard.mismatches)throw new Error('Audit not active');
 // With no auditing, first owner/action results are reused only inside a pass.
 reset();configure(1,0,0);initOwners();initActor(actors[0],100);invoke(actors[0]);let reuse=report();
 if(reuse.fast_masks!==40||reuse.cache_misses!==8||reuse.original_permission_calls!==48)throw new Error('No reuse');cases++;
 actors[0].add(36).writeU32(1);invoke(actors[0]);if(actors[0].add(56).readU32())throw new Error('Cross-pass stale answer');cases++;
 const direct=directInner(actors[0],owners[0],0);if(direct!==0x1500)throw new Error('Outside scope fallback');cases++;
 const collision=test(0,{collision:true});if(!collision.collisions)throw new Error('No collision coverage');
 test(0,{wrap:true});const disabled=test(0,{enabled:false});if(disabled.fast_masks||disabled.original_permission_calls!==48*6)throw new Error('Disabled control');
 const alias=test(5);if(alias.mismatches||alias.cache_misses<9)throw new Error('Pointer key not used');
 const nested=test(2);if(nested.nested_refreshes!==1||nested.mismatches)throw new Error('Nested scope not suspended');
 const changedDate=test(3);if(changedDate.state_changed!==1)throw new Error('Date not checked');
 const changedId=test(4);if(changedId.state_changed!==1)throw new Error('Full actor ID not checked');
 const mismatch=test(1);if(mismatch.mismatches!==1||mismatch.disabled_on_mismatch!==1)throw new Error('Mismatch did not disable');
 let fastCases=0,scheduleDecisions=0;
 if(cfg.fast){
  const registry=fn('smoke_registry','uint',['uint','uint']),schedule=fn('smoke_audit_schedule','uint',['uint','uint','uint']);
  reset();configure(1,4,31);
  if(registry(0,1)!==0||registry(4,0)!==0)throw new Error('Invalid/missing registry ID');fastCases+=2;
  for(let i=0;i<32;i++){if(registry(4+256*i,1)!==i+1)throw new Error('Directory collision insertion '+i);fastCases++;}
  for(let i=0;i<32;i++){if(registry(4+256*i,0)!==i+1||probes(i)!==i+1)throw new Error('Directory collision lookup '+i);fastCases++;}
  if(registry(4+256*32,1)!==0||registry(4+256*32,0)!==0)throw new Error('Full registry must fall back');fastCases+=2;
  for(const warmup of [0,1,4,64])for(const stride of [0,1,2,31,1021,0xffffffff])for(const n of [1,32,1025,2043]){
   if(schedule(warmup,stride,n)!==0)throw new Error('Audit schedule drift');scheduleDecisions+=n;fastCases++;
  }
  cases+=fastCases;
 }
 // Eight real, bounded native threads share read-only owners, with isolated per-thread cache state.
 reset();configure(1,4,31);initOwners();world.add(0xc0).writeU32(hours);startGate.writeU32(0);
 const create=new NativeFunction(Module.getGlobalExportByName('CreateThread'),'pointer',['pointer','size_t','pointer','pointer','uint','pointer']);
 const wait=new NativeFunction(Module.getGlobalExportByName('WaitForMultipleObjects'),'uint',['uint','pointer','int','uint']);
 const close=new NativeFunction(Module.getGlobalExportByName('CloseHandle'),'int',['pointer']);const handles=[];
 try{
  for(let i=0;i<8;i++){initActor(actors[i],100+i);const h=create(ptr(0),0,fake.worker,actors[i],0,ptr(0));if(h.isNull())throw new Error('CreateThread failed');handles.push(h);}
  const list=Memory.alloc(handles.length*8);handles.forEach((h,i)=>list.add(i*8).writePointer(h));startGate.writeU32(1);
  if(wait(handles.length,list,1,10000)!==0)throw new Error('Worker timeout');
  for(let i=0;i<8;i++)if(actors[i].add(56).readU32()||actors[i].add(64).readU32()!==100)throw new Error('Thread isolation failed '+i);
 }finally{startGate.writeU32(1);handles.forEach(h=>close(h));}
 const parallel=report();if(parallel.threads.length!==8||parallel.mismatches||parallel.no_slot_refreshes)throw new Error('Missing parallel coverage');cases+=800;
 if(cfg.fast&&(parallel.registry_slow_paths!==8||parallel.audited_masks!==1064))throw new Error('Registry reuse or exact audit schedule failed');
 write(loop,originalLoop);write(outer.add(4),savedCall);initActor(actors[0],100);invoke(actors[0]);if(actors[0].add(56).readU32())throw new Error('Restoration failed');cases++;
 rpc.exports={report(){return {kind:'access_mask_cache_smoke',cases_passed:cases,synthetic_worker_threads:8,parallel_refreshes:800,
   initial_bits_preserved:true,argument_and_loop_contract:true,per_pass_invalidation:true,full_actor_id_and_pointer_keys:true,
   collision_and_epoch_tests:true,nested_scope_fallback:true,date_change_fallback:true,mismatch_disable:true,callsite_restored:true,
   fast_lookup:cfg.fast,fast_cases:fastCases,audit_schedule_decisions:scheduleDecisions,
   state_bytes:stateSize,native_build:nativeInfo,repeat_example:reuse,parallel_counts:parallel};}};
}else{
 const world=gameSlot.readPointer();if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install before simulation');
 for(const g of cfg.guards)check(base.add(g.rva),g.bytes);
 originalRefresh.writePointer(base.add(0x823bc0));originalPermission.writePointer(base.add(0x7ef7c0));configure(cfg.enabled?1:0,64,1021);
 const outerSites=[0x362f95,0x39ede0],loop=base.add(0x824190),maskRelay=relay(loop,cm.access_mask);
 const outerRelays=outerSites.map(rva=>relay(base.add(rva),cm.refresh));
 const changes=[...outerSites.map((rva,i)=>({rva,patch:call(base.add(rva),outerRelays[i])})),{rva:0x824190,patch:loopPatch(loop,maskRelay)}];
 const expected=cfg.guards.map(g=>{const b=g.bytes.slice();for(const c of changes)for(let i=0;i<c.patch.length;i++){const offset=c.rva+i-g.rva;if(offset>=0&&offset<b.length)b[offset]=c.patch[i];}return {rva:g.rva,bytes:b};});
 // All code/state is ready before the first mutation; retained until owned process exit.
 for(const c of changes)write(base.add(c.rva),c.patch);keepAlive.push(...outerRelays,maskRelay);
 rpc.exports={report(){for(const g of expected)check(base.add(g.rva),g.bytes);return {kind:'country_pass_access_mask_cache',enabled:cfg.enabled,...report(),
  state_bytes:stateSize,slots:32,entries_per_slot:256,directory_buckets:cfg.fast?64:0,warmup_hits_per_thread:64,audit_stride:1021,new_worker_threads:0,
  outer_callsites:outerSites.map(rva=>'0x'+rva.toString(16)),mask_loop:'0x824190',original_predicate:'0x7ef7c0',rules_sha256:cfg.rules_sha256,disk_modified:false,
  behavior:'Six predicate calls become one mask request. Cache is scoped to one country-map refresh on the same worker, keyed by owner pointer/full ID. Audits compare all six bits; a mismatch disables caching globally. Other refresh callers aggregate without caching. Existing worker pool only.'};}};
}

rpc.exports={ready(){return {installed:true,telemetry:false};}};
