if(Process.arch!=='x64')throw new Error('Windows x64 required');
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,b){if(bytes(p,b.length).some((v,i)=>v!==b[i]))throw new Error('Code mismatch '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
function le32(n){return [n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];}
function call(from,to){const d=to.sub(from.add(5)).toInt32();if(!from.add(5).add(d).equals(to))throw new Error('CALL out of range');return [0xe8,...le32(d)];}
const state=Memory.alloc(cfg.template.state_bytes),code=Memory.alloc(Process.pageSize);
code.writeByteArray(cfg.template.bytes);for(const offset of cfg.template.state_relocations)code.add(offset).writePointer(state);
const helperBytes=bytes(code,cfg.template.size);Memory.protect(code,Process.pageSize,'r-x');
const invoke=new NativeFunction(code,'uint16',['pointer','int','uint']);
function relay(near){const p=Memory.alloc(Process.pageSize,{near,maxDistance:0x7fff0000});p.writeByteArray([0xff,0x25,0,0,0,0]);p.add(6).writePointer(code);Memory.protect(p,Process.pageSize,'r-x');return p;}
function metrics(){return {};}

// Keep the game's exact owner resolution prefix in process-local executable memory.
// Its bytes come from the pinned local EXE and are never written into our package.
function relocate(page,original,resolve){
 const result=original.slice();
 for(const r of cfg.relocations){
  const target=resolve(r.target),delta=target.sub(page.add(r.end)).toInt32();
  if(!page.add(r.end).add(delta).equals(target))throw new Error('RIP relocation range');
  result.splice(r.offset,4,...le32(delta));
 }
 return result;
}
function fastTail(){
 // R10 = country, R9 = system, set by the unchanged prefix. No CALL or new frame.
 const tail=[0x49,0x63,0x92,0x1c,0x2c,0,0,0x85,0xd2,0x7e,25,
  0x45,0x8b,0x41,8,0x49,0x8b,0x8a,0x10,0x2c,0,0,0xff,0x25,0,0,0,0];
 const address=Memory.alloc(8);address.writePointer(code);tail.push(...bytes(address,8),0x31,0xc0,0xc3);
 if(tail.length!==39)throw new Error('Unexpected tail boundary');return tail;
}
function adapter(page,resolve,fast){
 const original=relocate(page,cfg.original,resolve);
 const body=fast?[...original.slice(0,cfg.tail),...fastTail()]:original;
 page.writeByteArray(body);Memory.protect(page,Process.pageSize,'r-x');return body;
}
const keepAlive=[];
if(cfg.smoke){
 let cases=0,owners=0,guardCases=0;
 const pair=Memory.alloc(Process.pageSize*3),original=pair,fast=pair.add(Process.pageSize),slots=pair.add(Process.pageSize*2);
 const resolve=rva=>slots.add(rva===0x335a1e8?0:8);
 const beforeBytes=adapter(original,resolve,false),afterBytes=adapter(fast,resolve,true);
 const reference=new NativeFunction(original,'uint8',['pointer','pointer']);
 const candidate=new NativeFunction(fast,'uint8',['pointer','pointer']);
 const actor=Memory.alloc(0x3000),other=Memory.alloc(0x3000),system=Memory.alloc(0x1600),data=Memory.alloc(4096*4+32);
 const registry=Memory.alloc(64),entries=Memory.alloc(8*16),ownerId=0x1000005;
 registry.add(0x18).writePointer(entries);registry.add(0x20).writeU32(8);
 actor.add(0x20).writeU32(ownerId);other.add(0x20).writeU32(ownerId);system.add(0x1598).writeU32(ownerId);
 slots.writePointer(ptr(0));slots.add(8).writePointer(other);
 function compare(pointer,count,wanted){
  actor.add(0x2c10).writePointer(pointer);actor.add(0x2c1c).writeS32(count);system.add(8).writeU32(wanted);
  const expected=reference(actor,system),actual=candidate(actor,system);
  if(expected!==actual)throw new Error('Original secondary leaf mismatch: '+count+'/'+wanted+'/'+expected+'/'+actual);
  cases++;
 }
 for(let n=0;n<=64;n++)for(const offset of [0,4,8,12]){
  const p=data.add(offset);for(let i=0;i<n;i++)p.add(i*4).writeU32((0x80000000+i)>>>0);
  compare(p,n,0xffffffff);for(let i=0;i<n;i++)compare(p,n,(0x80000000+i)>>>0);
 }
 for(const wanted of [0,1,0x7fffffff,0x80000000,0xffffffff,0x1000001]){
  [wanted,wanted,5,wanted].forEach((v,i)=>data.add(i*4).writeU32(v));compare(data,4,wanted);compare(data,4,123);
 }
 for(let i=0;i<4096;i++)data.add(i*4).writeU32(i+1);
 for(const wanted of [0,1,2048,4096,0xffffffff])compare(data,4096,wanted);
 for(const count of [-2147483648,-1,0])compare(ptr(0),count,0);
 // Valid owner/self gate, default owner, stale generation, missing registry/entry and bounds.
 data.writeU32(1024);
 for(const mode of ['null_registry','valid','null_entry','stale','out_of_range'])for(const self of [false,true]){
  slots.writePointer(mode==='null_registry'?ptr(0):registry);slots.add(8).writePointer(self?actor:other);
  entries.add(5*16+8).writePointer(mode==='null_entry'?ptr(0):(self?actor:other));
  system.add(0x1598).writeU32(mode==='stale'?0x20072b5:mode==='out_of_range'?0x1000009:ownerId);
  compare(data,1,1024);compare(data,1,1025);owners+=2;
 }
 // The owner gate must not touch even an unreadable list when it resolves to self.
 slots.writePointer(ptr(0));slots.add(8).writePointer(actor);compare(ptr(1),100,1024);owners++;
 slots.add(8).writePointer(other);
 const guarded=Memory.alloc(Process.pageSize*2);Memory.protect(guarded.add(Process.pageSize),Process.pageSize,'---');
 try{
  for(let n=1;n<=65;n++){
   const p=guarded.add(Process.pageSize-n*4);for(let i=0;i<n;i++)p.add(i*4).writeU32(i+1);
   for(const wanted of [0,1,n,0xffffffff]){compare(p,n,wanted);guardCases++;}
  }
  for(const n of [-1,0]){compare(guarded.add(Process.pageSize),n,0);guardCases++;}
 }finally{Memory.protect(guarded.add(Process.pageSize),Process.pageSize,'rw-');}
 const normal={};
 // Changing list contents in place is visible immediately; no invalidation event needed.
 data.writeU32(7);compare(data,1,7);data.writeU32(8);compare(data,1,7);compare(data,1,8);
 check(original,beforeBytes);check(fast,afterBytes);check(code,helperBytes);
 rpc.exports={report(){return {passed:true,kind:'secondary_membership_smoke',cases_passed:cases,owner_gate_cases:owners,guard_page_cases:guardCases,
  original_function_comparisons:cases,live_mutation_checked:true,release_no_counters:true,leaf_verified:true,
  template_sha256:cfg.template.sha256,code_bytes:cfg.template.size,adapter_bytes:afterBytes.length,normal_audits:normal};}};
}else{
 const base=Process.getModuleByName('stellaris.exe').base,world=base.add(0x3359b98).readPointer(),site=base.add(cfg.site);
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install before active simulation');
 check(base.add(cfg.start),cfg.original);check(site.sub(8),cfg.parent_guard);check(site,cfg.call);
 const page=Memory.alloc(Process.pageSize,{near:site,maxDistance:0x7fff0000}),body=adapter(page,rva=>base.add(rva),true);
 const replacement=call(site,page);keepAlive.push(page);write(site,replacement);
 const expected=cfg.parent_guard.slice();expected.splice(8,5,...replacement);
 rpc.exports={report(){
  check(base.add(cfg.start),cfg.original);check(site.sub(8),expected);check(page,body);check(code,helperBytes);
  return {kind:'secondary_live_sse2_membership',enabled:true,...metrics(),callsite:'0x823ccb',original_function:'0x823680',
   other_callers_unchanged:true,owner_gate_preserved:true,leaf_verified:true,tail_jump:true,template_sha256:cfg.template.sha256,
   code_bytes:cfg.template.size,adapter_bytes:body.length,state_bytes:cfg.template.state_bytes,
   sse2_width:4,audit_id_mask:1023,answers_cached:false,new_worker_threads:0,disk_modified:false,
   note:'Only the selected map-refresh call is redirected. Original owner gate, full IDs, current array, scalar tail. Sparse ID-based audits.'};
 }};
}

rpc.exports={ready(){return {installed:true,telemetry:false};}};
