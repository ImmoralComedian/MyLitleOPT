if(Process.arch!=='x64')throw new Error('x64 required');
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,b){if(bytes(p,b.length).some((v,i)=>v!==b[i]))throw new Error('Code mismatch '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
function le32(n){return [n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];}
function call(from,to){const d=to.sub(from.add(5)).toInt32();if(!from.add(5).add(d).equals(to))throw new Error('CALL out of range');return [0xe8,...le32(d)];}
function relay(near,target){const p=Memory.alloc(Process.pageSize,{near,maxDistance:0x7fff0000});p.writeByteArray([0xff,0x25,0,0,0,0]);p.add(6).writePointer(target);Memory.protect(p,Process.pageSize,'r-x');return p;}
const storage=Memory.alloc(65536),originalStrict=Memory.alloc(8),originalLoose=Memory.alloc(8);
const base=cfg.smoke?ptr(0):Process.getModuleByName('stellaris.exe').base;
const gameSlot=cfg.smoke?Memory.alloc(8):base.add(0x3359b98),dbSlot=cfg.smoke?Memory.alloc(8):base.add(0x335a398);
const tidFn=new NativeFunction(Module.getGlobalExportByName('GetCurrentThreadId'),'uint',[]);
const symbols={state:storage,game_state_slot:gameSlot,system_db_slot:dbSlot,
 strict_original:originalStrict,loose_original:originalLoose,GetCurrentThreadId:Module.getGlobalExportByName('GetCurrentThreadId')};
let cm,nativeModule=null,nativeInfo=null;
if(cfg.native){
 nativeModule=Module.load(cfg.native.path);cm={};
 for(const exp of nativeModule.enumerateExports())if(exp.type==='function')cm[exp.name]=exp.address;
 const values=Memory.alloc(cfg.native.symbols.length*8);
 cfg.native.symbols.forEach((name,i)=>values.add(i*8).writePointer(symbols[name]));
 if(new NativeFunction(cm.native_bind,'uint',['pointer','uint'])(values,cfg.native.symbols.length)!==1)throw new Error('Sector binding failed');
 const lookup=new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer']);
 const imageBase=Memory.alloc(8),unwind={};
 for(const name of ['solve','strict','loose']){
  const entry=lookup(cm[name],imageBase,ptr(0));
  if(entry.isNull()||!imageBase.readPointer().equals(nativeModule.base))throw new Error('Missing Windows unwind '+name);
  unwind[name]={begin_rva:entry.readU32(),end_rva:entry.add(4).readU32(),unwind_rva:entry.add(8).readU32()};
 }
 nativeInfo={backend:'clang_O2_dll',algorithm:'layered_bfs',dll_sha256:cfg.native.dll_sha256,build_key:cfg.native.build_key,
  pe:cfg.native.binary,windows_unwind:unwind,retained_until_process_exit:true};
}else cm=new CModule(cfg.source,symbols);
const fn=(name,ret,args=[])=>new NativeFunction(cm[name],ret,args);
const stateSize=fn('state_size','uint')();if(stateSize>65536)throw new Error('Scratch too large');
const configure=fn('configure','void',['uint','uint','uint','uint']),metric=fn('metric','double',['uint']);
const names=['calls','eligible','fast_calls','compared','mismatches','unsupported_fallbacks','disabled_calls','visited_nodes','visited_edges',
 'reachable','unreachable','compared_reachable','compared_unreachable','disabled_on_mismatch','first_expected','first_actual','first_source','first_target'];
function reportMetrics(){const r={};names.forEach((n,i)=>r[n]=metric(i));return r;}
const keepAlive=[];
if(cfg.smoke){
 const game=Memory.alloc(0x600),db=Memory.alloc(64),entries=Memory.alloc(16*16),nodes=[],links=[];
 gameSlot.writePointer(game);dbSlot.writePointer(db);db.add(0x18).writePointer(entries);db.add(0x20).writeU32(16);
 for(let i=0;i<16;i++){nodes.push(Memory.alloc(0x15b0));links.push(Memory.alloc(16*32));entries.add(i*16+8).writePointer(nodes[i]);}
 const out=Memory.alloc(2),owner=Memory.alloc(4),sectorSlot=Memory.alloc(8),sector=Memory.alloc(16),maximum=Memory.alloc(2);
 sector.add(8).writeU32(7);sectorSlot.writePointer(sector);
 const solveArgs=['pointer','pointer','pointer','pointer','pointer','pointer','uint'];
 const newSolve=fn('solve','int',solveArgs);
 const baselineState=cfg.native?Memory.alloc(65536):null;
 const baseline=cfg.native?new CModule(cfg.source,{...symbols,state:baselineState}):null;
 const oldSolve=baseline?new NativeFunction(baseline.solve,'int',solveArgs):null;
 let checked=0,differential=0,seed=0x73f531;
 function solve(...args){
  const before=out.readU16(),actual=newSolve(...args);
  if(oldSolve){const after=out.readU16(),expected=oldSolve(...args);if(actual!==expected||out.readU16()!==after||after!==before)throw new Error('Old/new BFS mismatch');differential++;}
  return actual;
 }
 function random(n){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed%n;}
 function loadGraph(adjacency,owners,sectors){
  db.add(0x24).writeU32((adjacency.length)-1);
  adjacency.forEach((a,i)=>{nodes[i].add(8).writeU32(i);nodes[i].add(0x1598).writeU32(owners[i]);nodes[i].add(0x644).writeU32(sectors[i]);
   nodes[i].add(0x650).writePointer(links[i]);nodes[i].add(0x65c).writeU32(a.length);a.forEach((v,j)=>links[i].add(j*32+8).writeU32(v));});
 }
 function oracle(a,owners,sectors,from,to,wanted,empty,limit,required){
  const d=Array(a.length).fill(-1),q=[from];d[from]=0;
  for(let head=0;head<q.length;head++){
   const at=q[head];if(at===to)return d[at];if(d[at]>limit)continue;
   for(const next of a[at]){if(d[next]>=0||owners[next]!==wanted||(sectors[next]!==required&&!(empty&&sectors[next]===0xffffffff)))continue;d[next]=d[at]+1;q.push(next);}
  }return 65535;
 }
 for(let test=0;test<320;test++){
  const n=2+random(15),a=Array.from({length:n},()=>[]),owners=Array.from({length:n},()=>random(3)),sectors=Array.from({length:n},()=>[7,8,0xffffffff][random(3)]);
  for(let i=0;i<n;i++)for(let j=0;j<n;j++)if(i!==j&&random(7)===0)a[i].push(j);
  const from=random(n),to=random(n),wanted=random(3),allow=random(2),limit=random(6),required=test%5===0?0xffffffff:7;
  loadGraph(a,owners,sectors);owner.writeU32(wanted);maximum.writeU16(limit);sectorSlot.writePointer(required===7?sector:ptr(0));out.writeU16(0x5a5a);
  const expected=oracle(a,owners,sectors,from,to,wanted,allow,limit,required),actual=solve(nodes[from],nodes[to],out,owner,sectorSlot,maximum,allow);
  if(actual!==expected||out.readU16()!==0x5a5a)throw new Error('BFS fixture mismatch '+test);checked++;
 }
 function chain(){loadGraph([[1],[2],[3],[]],[1,1,1,1],[7,7,7,7]);owner.writeU32(1);maximum.writeU16(2);sectorSlot.writePointer(sector);}
 function kernel(expected,allow=0){const actual=solve(nodes[0],nodes[3],out,owner,sectorSlot,maximum,allow);if(actual!==expected)throw new Error('Boundary mismatch '+actual+' != '+expected);checked++;}
 chain();kernel(3);maximum.writeU16(1);kernel(65535);maximum.writeU16(2);
 nodes[1].add(0x1598).writeU32(2);kernel(65535);nodes[1].add(0x1598).writeU32(1);kernel(3);
 nodes[1].add(0x644).writeU32(0xffffffff);kernel(65535);kernel(3,1);nodes[1].add(0x644).writeU32(7);
 nodes[1].add(0x65c).writeU32(0);kernel(65535);chain();kernel(3);
 storage.add(4096*(cfg.native?6:8)).writeU32(0xffffffff);kernel(3); // epoch wrap must clear stamps
 nodes[0].add(8).writeU32(0x1000000);kernel(-1);chain();db.add(0x24).writeU32((4097)-1);kernel(-1);chain();
 links[0].add(8).writeU32(0x1000001);kernel(-1);chain();
 if(cfg.native){
  if(stateSize!==24728)throw new Error('Layered scratch size changed');
  const bigEntries=Memory.alloc(4096*16),bigNodes=Memory.alloc(4096*0x15b0),bigLinks=Memory.alloc(4096*32);
  const node=i=>bigNodes.add(i*0x15b0);
  for(let i=0;i<4096;i++){
   const p=node(i);bigEntries.add(i*16+8).writePointer(p);p.add(8).writeU32(i);p.add(0x1598).writeU32(1);p.add(0x644).writeU32(7);
   p.add(0x650).writePointer(bigLinks.add(i*32));p.add(0x65c).writeU32(i===4095?0:1);bigLinks.add(i*32+8).writeU32(i+1);
  }
  db.add(0x18).writePointer(bigEntries);db.add(0x20).writeU32(4096);db.add(0x24).writeU32((4096)-1);
  function large(expected,from=0,to=4095){if(solve(node(from),node(to),out,owner,sectorSlot,maximum,0)!==expected)throw new Error('Large graph mismatch');checked++;}
  maximum.writeU16(4094);large(4095);maximum.writeU16(4093);large(65535);maximum.writeU16(0);large(65535);large(0,4095,4095);
  maximum.writeU16(65535);large(4095);db.add(0x20).writeU32(4095);large(-1);db.add(0x20).writeU32(4096);
  node(2048).add(8).writeU32(0x1009520);large(-1);node(2048).add(8).writeU32(2048);
  storage.add(4096*6).writeU32(0xffffffff);large(4095);
  db.add(0x18).writePointer(entries);db.add(0x20).writeU32(16);
  loadGraph([[1,2],[3],[4],[5],[5],[]],[1,1,1,1,1,1],[7,7,7,7,7,7]);maximum.writeU16(2);
  function diamond(expected){if(solve(nodes[0],nodes[5],out,owner,sectorSlot,maximum,0)!==expected)throw new Error('Layer boundary mismatch');checked++;}
  diamond(3);nodes[1].add(0x1598).writeU32(2);diamond(3);nodes[2].add(0x1598).writeU32(2);diamond(65535);
  chain();nodes[0].add(0x65c).writeU32(257);kernel(-1);chain();
 }
 const expected=Memory.alloc(4),originalCalls=Memory.alloc(4),seen=Memory.alloc(48);
 const fake=new CModule('typedef unsigned short U16; typedef unsigned int U32; extern U32 expected,original_calls; extern void *seen[6]; U16 original(void *a,void *b,U16 *o,U32 *c,void **s,U16 *m){seen[0]=a;seen[1]=b;seen[2]=o;seen[3]=c;seen[4]=s;seen[5]=m;original_calls++;if(expected==65535)*o=65535;return (U16)expected;}',{expected,original_calls:originalCalls,seen});
 originalStrict.writePointer(fake.original);originalLoose.writePointer(fake.original);
 const carrier=Memory.alloc(Process.pageSize);
 const prefix=[0x48,0x83,0xec,0x38,0x4c,0x8b,0x54,0x24,0x60,0x4c,0x89,0x54,0x24,0x20,0x4c,0x8b,0x54,0x24,0x68,0x4c,0x89,0x54,0x24,0x28];
 const site=carrier.add(prefix.length),originalRelay=relay(site,fake.original),replacementRelay=relay(site,cm.strict),saved=call(site,originalRelay);
 carrier.writeByteArray([...prefix,...saved,0x48,0x83,0xc4,0x38,0xc3]);Memory.protect(carrier,Process.pageSize,'r-x');write(site,call(site,replacementRelay));
 const invoke=new NativeFunction(carrier,'uint16',['pointer','pointer','pointer','pointer','pointer','pointer']);
 function invokeCheck(value){out.writeU16(0xa55a);const result=invoke(nodes[0],nodes[3],out,owner,sectorSlot,maximum);if(result!==value||out.readU16()!==(value===65535?65535:0xa55a))throw new Error('Wrapper result/output mismatch');checked++;}
 storage.writeByteArray(new Uint8Array(65536));configure(tidFn(),1,2,3);expected.writeU32(3);
 for(let i=0;i<6;i++)invokeCheck(3);
 const warmup=reportMetrics();if(warmup.fast_calls!==2||warmup.compared!==4||warmup.mismatches)throw new Error('Warmup/audit cadence failed');
 [nodes[0],nodes[3],out,owner,sectorSlot,maximum].forEach((p,i)=>{if(!seen.add(i*8).readPointer().equals(p))throw new Error('Argument forwarding failed');});
 nodes[0].add(8).writeU32(0x1000000);expected.writeU32(44);invokeCheck(44);chain();
 maximum.writeU16(1);expected.writeU32(65535);invokeCheck(65535);chain();
 configure(tidFn(),1,0,1);expected.writeU32(2);invokeCheck(2);
 if(metric(4)!==1||metric(13)!==1)throw new Error('Mismatch did not disable replacement');
 expected.writeU32(11);invokeCheck(11);write(site,saved);expected.writeU32(12);invokeCheck(12);
 rpc.exports={report(){return {kind:'sector_bfs_smoke',cases_passed:checked,random_graphs:320,whole_output_contract:true,argument_forwarding:true,
  mutation_and_epoch_tests:true,mismatch_guard_passed:true,callsite_restored:true,warmup_counts:warmup,state_bytes:stateSize,
  native_build:nativeInfo,differential_cases:differential,full_4096_node_queue:!!cfg.native,layer_boundary_cases:!!cfg.native};}};
}else{
 const world=gameSlot.readPointer();if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install before active simulation only');
 if(!cfg.main_tid)throw new Error('Owned main TID required');
 for(const site of cfg.sites)check(base.add(site.rva),site.prefix);
 originalStrict.writePointer(base.add(0xa5b4c0));originalLoose.writePointer(base.add(0xa5be60));configure(cfg.main_tid,cfg.enabled?1:0,128,257);
 for(const site of cfg.sites){const target=base.add(site.rva),page=relay(target,cm[site.kind]),patch=call(target,page);write(target,patch);keepAlive.push({target,page,patch,kind:site.kind});}
 rpc.exports={report(){
  for(const site of keepAlive)check(site.target,site.patch);
  return {kind:'sector_live_bfs',enabled:cfg.enabled,...reportMetrics(),state_bytes:stateSize,native_build:nativeInfo,
   algorithm:cfg.native?'layered_bfs':'per_node_distance_bfs',main_thread_only:true,new_worker_threads:0,
   warmup_comparisons:128,audit_stride:257,max_nodes:4096,max_links_per_node:256,
   callsites:cfg.sites.map(s=>'0x'+s.rva.toString(16)),disk_modified:false,
   note:'No graph/result cache across calls. Bounded live traversal with reusable epoch-marked scratch. Unsupported inputs use original. First 128 eligible calls and every 257th compare original; detected mismatch disables replacement. Counters are live observations, not performance proof.'};
 }};
}

rpc.exports={ready(){return {installed:true,telemetry:false};}};
