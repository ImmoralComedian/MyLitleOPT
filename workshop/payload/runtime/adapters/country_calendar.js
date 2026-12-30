const calendarEmitPolicy=(()=>{
if(Process.arch!=='x64')throw new Error('Windows x64 required');
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,b){if(bytes(p,b.length).some((v,i)=>v!==b[i]))throw new Error('Code mismatch '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
function le32(n){return [n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];}
function imm64(p){const b=Memory.alloc(8);b.writePointer(p);return bytes(b,8);}
function call(from,to){const d=to.sub(from.add(5)).toInt32();if(!from.add(5).add(d).equals(to))throw new Error('CALL out of range');return [0xe8,...le32(d)];}
const names=['calls','skipped','scheduled','bad_state_fallback','disabled_pass','original_calls'];
function prepare(target,original,stateSlot,enabled,page,metrics,dailyDisabled=false){

 metrics.add(64).writeU32(enabled?1:0);
 const code=[],labels={},fixups=[];
 const emit=(...b)=>code.push(...b),label=n=>labels[n]=code.length;
 function branch(op,n){emit(...op);fixups.push({at:code.length,to:n});emit(0,0,0,0);}
 function inc(k){} // lock inc qword [r10+disp8]
 emit(0x49,0xba,...imm64(metrics)); // r10: writable counters, no stack/frame changes
 inc(0);
 emit(0x48,0xb8,...imm64(stateSlot),0x48,0x8b,0x0,0x48,0x85,0xc0);branch([0x0f,0x84],'fallback');
 emit(0x80,0xb8,0xa0,0,0,0,1);branch([0x0f,0x85],'fallback');
 emit(0x8b,0x80,0xc0,0,0,0,0x2d,...le32(43800000));
 emit(0x3d,...le32(2199*360*24));branch([0x0f,0x82],'fallback');
 emit(0x3d,...le32(4001*360*24));branch([0x0f,0x83],'fallback');
 emit(0x33,0xd2,0x41,0xb8,...le32(24),0x41,0xf7,0xf0); // unsigned hours / 24
 emit(0x44,0x8b,0x49,0x20,0x4c,0x01,0xc8); // 64-bit day + full unsigned country ID
 emit(0x33,0xd2,0x41,0xb8,...le32(30),0x49,0xf7,0xf0,0x85,0xd2);branch([0x0f,0x85],'not_due');
 inc(2);branch([0xe9],'forward');
 label('not_due');emit(0x41,0x83,0x7a,64,0);branch([0x0f,0x84],'disabled');
 inc(1);
 for(const offset of [0x194,0x1ac,0x1c4])emit(0xc7,0x81,...le32(offset),0,0,0,0);
 emit(0xc3);
 label('disabled');inc(4);branch([0xe9],'forward');
 label('fallback');inc(3);
 label('forward');inc(5);emit(0x49,0xbb,...imm64(original),0x41,0xff,0xe3); // tail jump: original RCX and return address
 for(const f of fixups)code.splice(f.at,4,...le32(labels[f.to]-(f.at+4)));
 if(code.length>256)throw Error('Calendar gate slot overflow');page.writeByteArray(code);
 const assembly=[];for(let offset=0;offset<code.length;){const ins=Instruction.parse(page.add(offset));assembly.push({offset,text:ins.toString()});offset+=ins.size;}
 // A true leaf: no stack, nonvolatile registers, nested calls, allocation or locks held across original code.
 if(assembly.some(i=>/\b(rsp|rbp|rbx|rsi|rdi|r12|r13|r14|r15)\b/.test(i.text)||/^(call|push|pop)\b/.test(i.text)))throw new Error('Unexpected non-leaf instruction');
 return {page,metrics,code,assembly,saved:bytes(target,5),patch:call(target,page)};
}

return prepare;})();
const calendarEmitEdict=(()=>{
if(Process.arch!=='x64')throw new Error('Windows x64 required');
const names=['calls','skipped','scheduled','bad_state_fallback','bad_context_fallback','disabled_pass','original_calls'];
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,b){if(bytes(p,b.length).some((x,i)=>x!==b[i]))throw new Error('Code mismatch '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
function le32(n){return [n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];}
function imm64(p){const b=Memory.alloc(8);b.writePointer(p);return bytes(b,8);}
function call(from,to){const d=to.sub(from.add(5)).toInt32();if(!from.add(5).add(d).equals(to))throw new Error('CALL out of range');return [0xe8,...le32(d)];}
function counts(p){const r={};names.forEach((n,i)=>r[n]=Number(p.add(i*8).readU64()));return r;}
function prepare(site,original,slot,enabled,page,metrics,dailyDisabled=false){

 metrics.add(64).writeU32(enabled?1:0);
 const code=[],labels={},fixups=[];const emit=(...b)=>code.push(...b),label=n=>labels[n]=code.length;
 function branch(op,to){emit(...op);fixups.push({at:code.length,to});emit(0,0,0,0);}
 function inc(i){}
 emit(0x49,0xba,...imm64(metrics));inc(0); // r10 counters
 emit(0x4c,0x8b,0xca); // r9 keeps original RDX across unsigned divisions
 emit(0x48,0x85,0xd2);branch([0x0f,0x84],'bad_context');
 emit(0x83,0x7a,8,4);branch([0x0f,0x85],'bad_context'); // country scope
 emit(0x83,0x7a,16,0xff);branch([0x0f,0x84],'bad_context');
 emit(0x48,0xb8,...imm64(slot),0x48,0x8b,0,0x48,0x85,0xc0);branch([0x0f,0x84],'bad_state');
 emit(0x80,0xb8,0xa0,0,0,0,1);branch([0x0f,0x85],'bad_state');
 emit(0x8b,0x80,0xc0,0,0,0,0x2d,...le32(43800000));
 emit(0x3d,...le32(2199*360*24));branch([0x0f,0x82],'bad_state');
 emit(0x3d,...le32(4001*360*24));branch([0x0f,0x83],'bad_state');
 emit(0x33,0xd2,0x41,0xbb,...le32(24),0x49,0xf7,0xf3); // rax = absolute day
 emit(0x41,0x8b,0x51,16,0x48,0x01,0xd0); // full unsigned country ID, 64-bit sum
 emit(0x33,0xd2,0x41,0xbb,...le32(30),0x49,0xf7,0xf3,0x85,0xd2);branch([0x0f,0x85],'not_due');
 inc(2);branch([0xe9],'forward');
 label('not_due');if(dailyDisabled){emit(0x80,0x79,0x71,0);branch([0x0f,0x85],'forward');}emit(0x41,0x83,0x7a,64,0);branch([0x0f,0x84],'disabled');
 inc(1);emit(0xb8,1,0,0,0,0xc3); // defer eligibility removal; original expiry branch already ran
 label('disabled');inc(5);branch([0xe9],'forward');
 label('bad_context');inc(4);branch([0xe9],'forward');
 label('bad_state');inc(3);
 label('forward');inc(6);emit(0x4c,0x89,0xca,0x49,0xbb,...imm64(original),0x41,0xff,0xe3);
 for(const f of fixups)code.splice(f.at,4,...le32(labels[f.to]-(f.at+4)));
 if(code.length>256)throw Error('Calendar gate slot overflow');page.writeByteArray(code);
 const assembly=[];for(let at=0;at<code.length;){const ins=Instruction.parse(page.add(at));assembly.push({offset:at,text:ins.toString()});at+=ins.size;}
 if(assembly.some(i=>/\b(rsp|rbp|rbx|rsi|rdi|r12|r13|r14|r15)\b/.test(i.text)||/^(call|push|pop)\b/.test(i.text)))throw new Error('Non-leaf gate');
 return {page,metrics,code,assembly,site,saved:bytes(site,5),patch:call(site,page)};
}

return prepare;})();
// Shared startup-only borrowed-frame registration. No hot JavaScript callbacks.
function maintenance96Prepare(base,spec,exportPointer){
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x30000000});
 const rva=page.sub(base).toUInt32();
 if(!base.add(rva).equals(page))throw Error('Maintenance unwind range');
 const code=[],labels={},fixups=[];
 const emit=(...b)=>code.push(...b),label=n=>labels[n]=code.length;
 const imm=p=>{const x=Memory.alloc(8);x.writePointer(p);return Array.from(new Uint8Array(x.readByteArray(8)));};
 const branch=(op,name)=>{emit(...op);fixups.push({at:code.length,name});emit(0,0,0,0);};
 const jump=r=>emit(0xff,0x25,0,0,0,0,...imm(base.add(r)));
 if(spec.kind==='visibility'){
  emit(0x48,0x8b,0xce,0x48,0xb8,...imm(exportPointer),0xff,0xd0,0x84,0xc0);
  branch([0x0f,0x85],'done');emit(...spec.before);jump(spec.continuation);
  label('done');jump(spec.skip);
 }else if(spec.kind==='edict_deadline'){
  emit(...spec.before);emit(0x45,0x85,0xed);branch([0x0f,0x8e],'native');
  emit(0x48,0xb8,...imm(base.add(0x3359b98)),0x48,0x8b,0,0x48,0x85,0xc0);branch([0x0f,0x84],'native');
  emit(0x80,0xb8,0xa0,0,0,0,1);branch([0x0f,0x85],'native');
  const u32=n=>[n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];
  emit(0x8b,0x80,0xc0,0,0,0,0x2d,...u32(43800000));
  emit(0x3d,...u32(2199*360*24));branch([0x0f,0x82],'native');
  emit(0x3d,...u32(4001*360*24));branch([0x0f,0x83],'native');
  emit(0x33,0xd2,0x41,0xbb,24,0,0,0,0x49,0xf7,0xf3,0x8b,0x57,0x20,0x48,0x01,0xd0);
  emit(0x83,0xfa,0xff);branch([0x0f,0x84],'native');
  emit(0x33,0xd2,0x41,0xbb,30,0,0,0,0x49,0xf7,0xf3,0x85,0xd2);branch([0x0f,0x84],'native');
  emit(0x4c,0x8b,0x97,0xb8,0x2c,0,0,0x48,0x8b,0x85,0x08,0x02,0,0,0x44,0x8b,0,0x41,0x8b,0xcd);
  label('record');emit(0x49,0x8b,0x42,0x10,0x48,0x85,0xc0);branch([0x0f,0x84],'native');
  emit(0x80,0x78,0x71,0);branch([0x0f,0x85],'native');
  emit(0x41,0x80,0x7a,0x18,0);branch([0x0f,0x85],'next');
  emit(0x45,0x3b,0x42,8);branch([0x0f,0x8f],'native');
  label('next');emit(0x49,0x83,0xc2,0x20,0xff,0xc9);branch([0x0f,0x85],'record');
  // Same nonvolatile end-of-loop values as an unchanged successful native pass.
  emit(0x41,0x8b,0xf5,0x45,0x8b,0xe5,0x49,0xc1,0xe4,5,0x4c,0x8b,0xf8,0x48,0x8d,0x87,0xb0,0x2c,0,0);
  jump(spec.skip);label('native');jump(spec.continuation);
 }else throw Error('Unknown maintenance gate');
 for(const f of fixups){const d=labels[f.name]-f.at-4;code.splice(f.at,4,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255);}
 if(code.length>640)throw Error('Maintenance code bound');
 page.writeByteArray(code);
 const recipe=spec.frame.slice();recipe[0]&=7;
 if(recipe.length>192)throw Error('Maintenance unwind bound');
 page.add(768).writeByteArray([0x21,0,0,spec.frame[3]]);
 page.add(832).writeByteArray(recipe);
 [spec.primary[0],spec.primary[1],rva+832].forEach((v,i)=>page.add(772+4*i).writeU32(v));
 const table=Memory.alloc(12);
 [rva,rva+code.length,rva+768].forEach((v,i)=>table.add(4*i).writeU32(v));
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Maintenance RX protection');
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'bool',['pointer','uint','pointer']);
 const remove=new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'bool',['pointer']);
 if(!add(table,1,base))throw Error('Maintenance unwind registration');
 const at=base.add(spec.site),delta=page.sub(at.add(5)).toInt32();
 if(!at.add(5).add(delta).equals(page)){remove(table);throw Error('Maintenance jump range');}
 const patch=[0xe9,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255];
 while(patch.length<spec.before.length)patch.push(0x90);
 return {page,table,code,at,before:spec.before,after:patch,patch,registered:true,
  unregister(){if(this.registered){if(!remove(table))throw Error('Maintenance unwind removal');this.registered=false;}}};
}
// Startup-only correction: a fleet target is not a yes/no parameter.
// Borrow the original parser frame; retain its native temporary destructor.
const calendarFailed=[];
function calendarCheck(at,expected){
 const actual=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==actual[i]))throw Error('Calendar guard '+at);
}
function calendarPrepare(base){
 const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.sites[0].site),maxDistance:0x3fff0000});
 const state=Memory.alloc(128*cfg.sites.length);
 const gates=cfg.sites.map((s,i)=>{
  const emit=s.kind==='policy'?calendarEmitPolicy:calendarEmitEdict;
  const gate=emit(base.add(s.site),base.add(s.target),base.add(cfg.world),cfg.enabled,page.add(i*256),state.add(i*128),!!s.daily_disabled);
  return {...gate,at:base.add(s.site),before:s.before};
 });
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Calendar page protection');
 const deadline=maintenance96Prepare(base,cfg.deadline.gate,null);
 gates.push(deadline);
 return {page,state,gates,deadline};
}
function calendarRestore(applied,write){
 const failures=[];
 for(const gate of applied.slice().reverse()){
  try{write(gate.at,gate.before.length,p=>p.writeByteArray(gate.before));calendarCheck(gate.at,gate.before);}
  catch(error){failures.push(String(error));}
 }
 if(failures.length)throw Error('Calendar rollback incomplete: '+failures.join('; '));
}
function calendarCommit(prepared,write=Memory.patchCode){
 const applied=[];calendarFailed.push(prepared);
 try{
  if(!cfg.omit169.includes(48))for(const gate of prepared.gates){
   applied.push(gate);write(gate.at,gate.before.length,p=>p.writeByteArray(gate.patch));calendarCheck(gate.at,gate.patch);
  }
 }catch(error){
  calendarRestore(applied,write);prepared.deadline.unregister();calendarFailed.pop();throw error;
 }
 calendarFailed.pop();return prepared;
}
function calendarInstall(base,write=Memory.patchCode){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install calendar before simulation');
 for(const guard of [...cfg.guards,...cfg.deadline.guards])calendarCheck(base.add(guard.rva),guard.bytes);
 for(const site of cfg.sites)calendarCheck(base.add(site.site),site.before);
 calendarCheck(base.add(cfg.deadline.gate.site),cfg.deadline.gate.before);
 return calendarCommit(calendarPrepare(base),write);
}
let calendarKeep;
if(!cfg.fixture){
 calendarKeep=calendarInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:calendarKeep.gates.length,period_days:30,deadline_admission:true,fleet_cycle_days:2880,merge_target_parser:"native_4.6.2"};}};
}
