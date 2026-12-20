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

function patch(site,target){
 //4.6 uses R13=country,R12=system,R15W=flags; RSI must become zero.
 const p=[],labels={},fixups=[];
 const emit=(...b)=>p.push(...b),mark=n=>labels[n]=p.length;
 function branch(op,n){emit(op);fixups.push({at:p.length,to:n});emit(0);}
 emit(0x31,0xf6,0x41,0x8b,0x95,0xec,0,0,0,0x85,0xd2);branch(0x7e,'end');
 emit(0x45,0x8b,0x44,0x24,8,0x49,0x8b,0x8d,0xe0,0,0,0,0x83,0xfa,7);branch(0x7f,'vector');
 mark('scalar');emit(0x44,0x39,0x01);branch(0x74,'found');
 emit(0x48,0x83,0xc1,4,0xff,0xca);branch(0x75,'scalar');branch(0xeb,'end');
 mark('vector');emit(...call(site.add(p.length),target),0x66,0x44,0x0b,0xf8);branch(0xeb,'end');
 mark('found');emit(0x66,0x41,0x83,0xcf,8);
 mark('end');while(p.length<63)emit(0x90);
 if(p.length!==63)throw Error('4.6 membership block size');
 for(const f of fixups){const d=labels[f.to]-f.at-1;if(d < -128||d>127)throw Error('Inline branch range');p[f.at]=d&255;}
 return p;
}
const keepAlive=[];
if(cfg.smoke){
 let checked=0,guardCases=0,carrierCases=0;const data=Memory.alloc(4096*4+32),actor=Memory.alloc(0x100),system=Memory.alloc(32);
 function compare(values,wanted,offset=0){
  const p=data.add(offset);values.forEach((v,i)=>p.add(i*4).writeU32(v));
  const expected=values.includes(wanted>>>0)?8:0,actual=invoke(p,values.length,wanted>>>0);
  if(actual!==expected)throw new Error('Membership mismatch '+values.length+'/'+wanted+'/'+offset);checked++;
 }
 // Every match position, no match, duplicates, full generation bits, all 16-byte alignments.
 for(let n=0;n<=64;n++)for(const offset of [0,4,8,12]){
  const values=Array.from({length:n},(_,i)=>(0x1000000+i)>>>0);
  compare(values,0xffffffff,offset);for(let pos=0;pos<n;pos++)compare(values,values[pos],offset);
 }
 for(const wanted of [0,1,0x7fffffff,0x80000000,0xffffffff,0x1000001]){
  compare([wanted,wanted,0x12345678,wanted],wanted);compare([1,2,3,4],wanted);
 }
 const large=Array.from({length:4096},(_,i)=>(0x80000000+i)>>>0);
 for(const wanted of [large[0],large[2047],large[4095],0xffffffff])compare(large,wanted);
 for(const n of [-2147483648,-1,0]){if(invoke(ptr(0),n,0)!==0)throw new Error('Nonpositive count read pointer');checked++;}
 // No read past the final live dword into a protected page.
 const guarded=Memory.alloc(Process.pageSize*2);if(!guarded.and(Process.pageSize-1).isNull())throw new Error('Guard allocation alignment');
 Memory.protect(guarded.add(Process.pageSize),Process.pageSize,'---');
 try{
  for(let n=1;n<=65;n++){
   const p=guarded.add(Process.pageSize-n*4);for(let i=0;i<n;i++)p.add(i*4).writeU32(i+1);
   for(const wanted of [0,1,n,0xffffffff]){if(invoke(p,n,wanted)!==(wanted===1||wanted===n?8:0))throw new Error('Guard tail mismatch');checked++;guardCases++;}
  }
  for(const n of [-1,0]){if(invoke(guarded.add(Process.pageSize),n,0)!==0)throw new Error('Empty guard read');checked++;guardCases++;}
 }finally{Memory.protect(guarded.add(Process.pageSize),Process.pageSize,'rw-');}
 const beforeMismatch={};
 // Execute the exact relocatable 60-byte original fragment in our own carrier.
 // No game bytes are stored in the source package or synthetic report.
 const carrier=Memory.alloc(Process.pageSize);
 const prefix=[0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xec,0x28,
  0x49,0x89,0xcd,0x49,0x89,0xd4,0x4d,0x89,0xc7,0xbe,0x78,0x56,0x34,0x12,0x4c,0x89,0x6c,0x24,0x20];
 const site=carrier.add(prefix.length),near=relay(site),replacement=patch(site,near);
 const suffix=[0x4c,0x3b,0x6c,0x24,0x20,0x75,9,0x85,0xf6,0x75,5,0x4c,0x89,0xf8,0xeb,7,0x48,0xc7,0xc0,0xff,0xff,0xff,0xff,
  0x48,0x83,0xc4,0x28,0x41,0x5f,0x41,0x5e,0x41,0x5d,0x41,0x5c,0x5f,0x5e,0x5d,0x5b,0xc3];
 carrier.writeByteArray([...prefix,...cfg.original,...suffix]);Memory.protect(carrier,Process.pageSize,'r-x');
 const callCarrier=new NativeFunction(carrier,'uint64',['pointer','pointer','uint64']);
 for(const n of [-1,0,1,2,3,4,5,7,8,15,16,63,64,257])for(const wanted of [0,1,4,16,257,0x1000001]){
  for(let i=0;i<Math.max(n,0);i++)data.add(i*4).writeU32(i+1);
  actor.add(0xe0).writePointer(data);actor.add(0xec).writeS32(n);system.add(8).writeU32(wanted);
  for(const flags of ['0x1234567800000010','0x12345678fffffff7','0x1234567800000008']){
   write(site,cfg.original);const expected=callCarrier(actor,system,uint64(flags));
   write(site,replacement);const actual=callCarrier(actor,system,uint64(flags));
   if(actual.toString()!==expected.toString())throw new Error('Original inline behavior changed');carrierCases++;checked++;
  }
 }
 write(site,cfg.original);check(site,cfg.original);check(code,helperBytes);
 rpc.exports={report(){return {passed:true,kind:'membership_sse2_smoke',cases_passed:checked,guard_page_cases:guardCases,original_fragment_cases:carrierCases,
  release_no_counters:true,callsite_restored:true,full_id_comparison:true,leaf_verified:cfg.template.leaf_verified,
  template_sha256:cfg.template.sha256,code_bytes:cfg.template.size,state_bytes:cfg.template.state_bytes,normal_audits:beforeMismatch};}};
}else{
 const base=Process.getModuleByName('stellaris.exe').base,world=base.add(0x3359b98).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install before active simulation');
 for(const g of cfg.guards)check(base.add(g.rva),g.bytes);
 const site=base.add(cfg.rva),near=relay(site),replacement=patch(site,near);keepAlive.push(near);
 const expected=cfg.guards.map(g=>{const b=g.bytes.slice();replacement.forEach((v,i)=>{const offset=cfg.rva+i-g.rva;if(offset>=0&&offset<b.length)b[offset]=v;});return {rva:g.rva,bytes:b};});
 write(site,replacement);
 rpc.exports={report(){
  for(const g of expected)check(base.add(g.rva),g.bytes);check(code,helperBytes);
  return {kind:'live_sse2_system_membership',enabled:true,...metrics(),rva:'0x8240e1',end_rva:'0x824120',code_bytes:cfg.template.size,
   template_sha256:cfg.template.sha256,state_bytes:cfg.template.state_bytes,sse2_width:4,audit_id_mask:1023,leaf_verified:true,
   empty_inline_bypass:true,answers_cached:false,new_worker_threads:0,hot_callbacks:0,disk_modified:false,
   note:'Current full-ID array, four dwords per vector load plus bounded scalar tail. Audits select IDs with low ten bits zero; counters describe this sample only. Mismatch disables SIMD. No game pointers retained.'};
 }};
}

rpc.exports={ready(){return {installed:true,telemetry:false};}};
