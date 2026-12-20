if(Process.arch!=='x64')throw new Error('Windows x64 required');
const base=Process.getModuleByName('stellaris.exe').base;
const bytes=(p,n)=>Array.from(new Uint8Array(p.readByteArray(n)));
function check(p,b){if(bytes(p,b.length).some((x,i)=>x!==b[i]))throw new Error('Code mismatch '+p);}
const worldSlot=base.add(0x3359b98),world=worldSlot.readPointer();
if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install before active simulation');
for(const site of cfg.sites)check(base.add(site.guard_rva),site.guard);
const dll=Module.load(cfg.native.path),exports={};
for(const e of dll.enumerateExports())if(e.type==='function')exports[e.name]=e.address;
const bindings=Memory.alloc(88);
const values=[worldSlot,base.add(0x335a210),base.add(0x3358858),base.add(0x3358870),
 base.add(0x3397368),base.add(0x2a42d50),base.add(0x335bba8),base.add(0x827c20),base.add(0x824740),base.add(0x335acec),base.add(0x3396cb0)];
values.forEach((p,i)=>bindings.add(i*8).writePointer(p));
const bind=new NativeFunction(exports.configure,'uint',['pointer','uint','uint','uint','uint']);
if(bind(bindings,11,cfg.audit_stride,['all','dependencies'].includes(cfg.mode)?1:0,cfg.mode==='all'?1:0)!==1)throw new Error('Native configure failed');
const bindSelector=new NativeFunction(exports.configure_selector,'uint',['pointer','pointer','uint']);
if(bindSelector(base.add(0x3358fa8),base.add(0x85efa0),cfg.audit_stride)!==1)throw new Error('Selector configure failed');
const traditionBindings=Memory.alloc(40);
[base.add(0x3358f98),base.add(0x516ad0),base.add(0x51a830),base.add(0x51a8d0),Module.getGlobalExportByName('GetCurrentThreadId')]
 .forEach((p,i)=>traditionBindings.add(i*8).writePointer(p));
const bindTradition=new NativeFunction(exports.configure_tradition,'uint',['pointer','uint','uint']);
if(bindTradition(traditionBindings,5,cfg.audit_stride)!==1)throw new Error('Tradition configure failed');
const lookup=new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer']);
const imageBase=Memory.alloc(8),unwind={};
for(const name of new Set(cfg.sites.map(s=>s.export))){
 const entry=lookup(exports[name],imageBase,ptr(0));
 if(entry.isNull()&&name==='periodic_country'&&cfg.periodic_leaf.verified){
  check(dll.base.add(cfg.periodic_leaf.rva),cfg.periodic_leaf.bytes);
  unwind[name]={leaf:true,stack_unchanged:true};continue;
 }
 if(entry.isNull()||!imageBase.readPointer().equals(dll.base))throw new Error('Missing unwind '+name);
 unwind[name]={begin:entry.readU32(),end:entry.add(4).readU32()};
}
const keep=[];
for(const site of cfg.sites){
 const address=base.add(site.site),relay=Memory.alloc(Process.pageSize,{near:address,maxDistance:0x7fff0000});
 relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(exports[site.export]);
 Memory.protect(relay,Process.pageSize,'r-x');
 const delta=relay.sub(address.add(5)).toInt32();
 if(!address.add(5).add(delta).equals(relay))throw new Error('Call outside range');
 const patch=[0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255];
 Memory.patchCode(address,5,p=>p.writeByteArray(patch));check(address,patch);
 keep.push({address,patch,relay});
}
const metric=new NativeFunction(exports.metric,'double',['uint']);
const disabled=new NativeFunction(exports.is_disabled,'uint',[]),stateBytes=new NativeFunction(exports.state_bytes,'uint',[]);
const selectorDisabled=new NativeFunction(exports.selector_is_disabled,'uint',[]);
const traditionDisabled=new NativeFunction(exports.tradition_is_disabled,'uint',[]);
const names=['calls','cache_hits','cache_misses','audits','mismatches','unsupported','busy_fallbacks','bypass',
 'nonempty_source_calls','snapshot_words','periodic_calls','periodic_skipped','periodic_due','dirty_forced',
 'cadence_fallbacks','original_branch_calls','output_invalidations','unstable_input',
 'selector_calls','selector_fast','selector_fallbacks','selector_audits','selector_mismatches',
 'nonempty_hits','nonempty_audits','nonempty_misses','source_entries','empty_descriptor_sources',
 'weighted_descriptor_sources','weighted_descriptor_calls','weighted_descriptor_hits','weighted_descriptor_audits','weighted_descriptor_misses',
 'tradition_calls','tradition_eligible','tradition_fallbacks','tradition_audits','tradition_mismatches','tradition_audit_busy',
 'tradition_records_eligible','tradition_records_audits','tradition_static_probes','tradition_condition_probes'];
rpc.exports={report(){
 for(const hook of keep)check(hook.address,hook.patch);
 const data={};names.forEach((name,i)=>data[name]=metric(i));
 return {kind:'country_modifiers_'+cfg.mode,mode:cfg.mode,enabled:true,...data,disabled_on_mismatch:disabled(),
  selector_disabled:selectorDisabled(),selector_only:cfg.mode==='selector',dependency_pruning:true,
  tradition_disabled:traditionDisabled(),tradition_audit_kind:'Original call routing; original executes once, no duplicate application.',
  state_bytes:stateBytes(),audit_stride:cfg.audit_stride,period_days:cfg.mode==='all'?90:5,original_period_days:5,
  sites:cfg.sites.map(s=>'0x'+s.site.toString(16)),native_build:cfg.native,windows_unwind:unwind,
  hot_js_callbacks:0,extra_workers:0,disk_modified:false,forced_callers_preserved:true,
  scope:'Traditions mode skips context preparation only with no swaps, no conditions, an invalid fallback and ordinary mode; constant bonuses still use the original apply function. Dependency mode patches the faction producer, selector mode patches three calls in 0x82a170. All mode includes all and the 90-day pulse.'};
}};

rpc.exports={ready(){return {installed:true,telemetry:false};}};
