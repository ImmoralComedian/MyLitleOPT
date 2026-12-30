// Own mid-function adapter. The existing frame and nonvolatile registers are retained.
function batchJump(from,to){
 const d=to.sub(from.add(5)).toInt32();
 if(!from.add(5).add(d).equals(to))throw new Error('Batch branch outside rel32');
 return [0xe9,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
}
function batchBytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function batchCheck(p,expected){
 if(batchBytes(p,expected.length).some((v,i)=>v!==expected[i]))throw new Error('Batch guard '+p);
}
// Resolve the two existing CALLs once at installation, never inside the hot path.
function batchNumericLoopReady(base,sites,targets){
 if(sites.length!==2||targets.length!==2)return false;
 return sites.every((site,i)=>{
  const call=base.add(site);if(call.readU8()!==0xe8)return false;
  let target=call.add(5).add(call.add(1).readS32());
  if(batchBytes(target,6).every((v,n)=>v===[0xff,0x25,0,0,0,0][n]))target=target.add(6).readPointer();
  return target.equals(targets[i]);
 });
}
function prepareBatchGate(base,site,resume,description,target,primary,saved,frame,fastLoop=false,suppliedPage=null){
 // The chain's RVAs use the game image base. Allocate above it, within rel32 reach.
 const page=suppliedPage||Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x3ff00000});
 const rva=page.sub(base).toUInt32();
 if(!base.add(rva).equals(page)||rva>=0x80000000)throw new Error('Invalid batch image-relative allocation');
 const code=[],boundaries=[];
 const emit=(...v)=>{boundaries.push(code.length);code.push(...v);};
 const rejects=[];
 const reject=condition=>{rejects.push(code.length);emit(0x0f,condition,0,0,0,0);};
 // These shapes always returned fallback in the DLL. Reject before setting up
 // its call/frame; the original loop and displaced load remain untouched.
 emit(0x41,0x8b,0x44,0x24,0x44); // EAX=source record count
 emit(0x83,0xe8,0x04);emit(0x83,0xf8,0x7c);reject(0x87); // unsigned count-4 > 124
 emit(0x8b,0x46,0x1c);emit(0x3d,0x0,0x01,0,0);reject(0x87); // destination > 256
 emit(0x3b,0x46,0x44);reject(0x85); // inconsistent destination lengths
 if(fastLoop){
  // Building an index for a large destination costs more than the existing
  // validated hint/SSE loop for <=16 source records and >=8x as many keys.
  emit(0x41,0x8b,0x4c,0x24,0x44); // ECX=source count; EAX=destination count
  emit(0x83,0xf9,0x10);emit(0x77,0x0b); // >16: skip this cost decision
  emit(0xc1,0xe1,0x03);emit(0x3b,0xc1);reject(0x83); // destination >= 8*source
 }
 emit(0x48,0x8b,0xce); // RCX=destination (RSI)
 emit(0x49,0x8b,0xd4); // RDX=source (R12)
 emit(0x4c,0x8b,0xc3); // R8=scale (RBX)
 emit(0x45,0x8b,0xce); // R9D=allow (R14D)
 emit(0x44,0x89,0x6c,0x24,0x20); // fifth argument=exclude (R13D)
 const address=Memory.alloc(8);address.writePointer(target);
 emit(0x48,0xb8,...batchBytes(address,8));
 emit(0xff,0xd0);const afterCall=code.length;
 emit(0x85,0xc0);
 const branch=code.length;emit(0x0f,0x84,0,0,0,0);
 emit(0xd1,0xe8); // result bit1 = at least one selected record
 emit(0x41,0x88,0xc7); // R15B=applied
 emit(0x8b,0x44,0x24,0x40); // original description filter
 emit(...batchJump(page.add(code.length),description));
 const fallback=code.length;
 // An empty numeric loop jumps straight to descriptions, without reloading EAX.
 // Restore its filter for both rejected and DLL-declined packets.
 emit(0x8b,0x44,0x24,0x40);
 emit(...saved);
 emit(...batchJump(page.add(code.length),resume));
 const d=fallback-(branch+6);code.splice(branch+2,4,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255);
 for(const at of rejects){const skip=fallback-at-6;code.splice(at+2,4,skip&255,(skip>>>8)&255,(skip>>>16)&255,(skip>>>24)&255);}
 if(code.length>=0x100)throw new Error('Batch stub overlaps unwind info');
 page.writeByteArray(code);
 // No new stack frame: a zero-prolog secondary range chains to the existing frame.
 page.add(0x100).writeByteArray([0x21,0,0,0]);
 // No C++ description object exists at this point. Reuse only the original frame
 // recipe, not its later-phase termination handler with an unrelated ControlPc.
 const recipe=frame.slice();recipe[0]&=7;
 page.add(0x120).writeByteArray(recipe);
 [primary[0],primary[1],rva+0x120].forEach((v,i)=>page.add(0x104+4*i).writeU32(v));
  const table=Memory.alloc(36);
 table.writeU32(rva);table.add(4).writeU32(rva+code.length);table.add(8).writeU32(rva+0x100);
 cfg.fleet.admission.forEach((site,i)=>{
  const off=site.unwind_offset,recipe=site.frame.slice();recipe[0]&=7;
  if(recipe.length>96||site.offset+site.gate.length>off)throw Error('Fleet admission unwind overlap');
  page.add(off).writeByteArray([0x21,0,0,0]);
  page.add(off+32).writeByteArray(recipe);
  [site.primary[0],site.primary[1],rva+off+32].forEach((v,k)=>page.add(off+4+4*k).writeU32(v));
  [rva+site.offset,rva+site.offset+site.gate.length,rva+off].forEach((v,k)=>table.add(12*(i+1)+4*k).writeU32(v));
 });

 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Modifier page protection');
 const patch=batchJump(site,page);
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'uint8',['pointer','uint','pointer']);
 if(!add(table,3,base))throw new Error('Batch unwind registration failed');
 return {page,table,code,boundaries,afterCall,fallback,patch,saved};
}

const modifierFailed=[];
function modifierModules(base,load){
 const numeric=load(cfg.natives.accumulation.path),batch=load(cfg.natives.batch.path);
 const bindings=Memory.alloc(32);
 [base.add(cfg.metadata),base.add(0x2c9bf0),base.add(0x2c9e30),Module.getGlobalExportByName('GetCurrentThreadId')]
  .forEach((p,i)=>bindings.add(i*8).writePointer(p));
 if(new NativeFunction(numeric.getExportByName('configure'),'uint',['pointer','uint','uint'])(bindings,4,cfg.audit_stride)!==1)
  throw Error('Modifier numeric configuration');
 if(new NativeFunction(batch.getExportByName('configure'),'uint',['pointer'])(base.add(cfg.metadata))!==1)
  throw Error('Modifier batch configuration');
 const layout=load(cfg.natives.layout_index.path),layoutBindings=Memory.alloc(32);
 [base.add(cfg.layout.original),base.add(cfg.layout.mapping),base.add(cfg.metadata),Module.getGlobalExportByName('GetCurrentThreadId')]
  .forEach((p,i)=>layoutBindings.add(i*8).writePointer(p));
 if(new NativeFunction(layout.getExportByName('li_configure'),'uint',['pointer','uint'])(layoutBindings,4)!==1)
  throw Error('Modifier layout configuration');
 const consumer=load(cfg.natives.ui_numeric.path);
 if(new NativeFunction(consumer.getExportByName('single_configure'),'uint',['pointer'])(base.add(cfg.metadata))!==1)
  throw Error('Modifier UI configuration');
 if(new NativeFunction(consumer.getExportByName('economic_configure'),'uint',['pointer'])(base)!==1)
  throw Error('Economic numeric configuration');
 const hangar=load(cfg.natives.hangar_update.path),hangarBindings=Memory.alloc(64);
 [cfg.hangar.original,cfg.hangar.registry,cfg.hangar.fallback,cfg.metadata,cfg.hangar.getter,cfg.hangar.launch,cfg.hangar.battle_factor,cfg.hangar.capacity]
  .forEach((rva,i)=>hangarBindings.add(i*8).writePointer(base.add(rva)));
 if(new NativeFunction(hangar.getExportByName('hangar_configure'),'uint',['pointer','uint'])(hangarBindings,8)!==1)
  throw Error('Hangar configuration');
 const fleetBindings=Memory.alloc(88);
 cfg.fleet.bindings.forEach((rva,i)=>fleetBindings.add(8*i).writePointer(base.add(rva)));
 fleetBindings.add(80).writePointer(Module.getGlobalExportByName('GetCurrentThreadId'));
 if(new NativeFunction(hangar.getExportByName('fleet_configure'),'uint',['pointer','uint'])(fleetBindings,11)!==1)
  throw Error('Fleet schedule configuration');
 if(new NativeFunction(hangar.getExportByName('world_configure'),'uint',['pointer'])(base)!==1)
  throw Error('Fleet traversal configuration');
 if(new NativeFunction(hangar.getExportByName('ship97_configure'),'uint',['pointer'])(base)!==1)
  throw Error('Ship maintenance configuration');
 const summaryBindings=Memory.alloc(32);
 [base,new NativeFunction(Module.getGlobalExportByName('GetProcessHeap'),'pointer',[])(),
  Module.getGlobalExportByName('HeapAlloc'),Module.getGlobalExportByName('HeapFree')]
  .forEach((p,i)=>summaryBindings.add(8*i).writePointer(p));
 if(new NativeFunction(hangar.getExportByName('fleet100_configure'),'uint',['pointer','uint'])(summaryBindings,4)!==1)
  throw Error('Fleet summary configuration');
 const lookup=new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer']);
 const image=Memory.alloc(8);
 for(const [module,name] of [[numeric,'add_unscaled'],[numeric,'add_scaled'],[batch,'try_batch'],[layout,'li_lookup'],[consumer,'li_single'],[consumer,'economic_add'],[hangar,'hangar_fused'],[hangar,'ship97_service'],...cfg.summary.sites.filter(s=>s.export!=='fleet100_monthly').map(s=>[hangar,s.export]),...cfg.fleet.sites.map(s=>[hangar,s.export]),...cfg.fleet.walk.filter(s=>s.export!=='world_record_move').map(s=>[hangar,s.export])]){
  if(lookup(module.getExportByName(name),image,ptr(0)).isNull()||!image.readPointer().equals(module.base))
   throw Error('Modifier native unwind '+name);
 }
 return {numeric,batch,bindings,layout,layoutBindings,consumer,hangar};
}
// Only a leaf JMP is added. Validate the existing page layout before writing it.
function economicRelayLayout(){
 const offset=cfg.economic.offset, ranges=[[0,0x100],[0x100,0x120+cfg.batch.frame.length],[0x180,0x1a0],
  [cfg.layout.offset,cfg.layout.offset+cfg.layout.gate.length],
  [cfg.consumer.offset,cfg.consumer.offset+cfg.consumer.gate.length],[cfg.hangar.offset,cfg.hangar.offset+14]];
 for(const s of [...cfg.fleet.sites,...cfg.fleet.walk,...cfg.ship.sites,...cfg.summary.sites])ranges.push([s.offset,s.offset+14]);
 for(const s of cfg.fleet.admission)ranges.push([s.offset,s.offset+s.gate.length],[s.unwind_offset,s.unwind_offset+32+s.frame.length]);
 if(!Number.isInteger(offset)||offset<0||offset+14>Process.pageSize||ranges.some(([a,b])=>offset<b&&offset+14>a))
  throw Error('Economic relay overlaps existing page');
}
function modifierPrepare(base,modules,gate=prepareBatchGate){
 economicRelayLayout();
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x3ff00000});
 const targets=cfg.sites.map(s=>modules.numeric.getExportByName(s.export));
 const patches=cfg.sites.map((s,i)=>{
  const relay=page.add(0x180+i*16),at=base.add(s.site);
  relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(targets[i]);
  const bytes=batchJump(at,relay);bytes[0]=0xe8;
  return {at,before:s.before,bytes};
 });
 const leaf=page.add(cfg.layout.offset);leaf.writeByteArray(cfg.layout.gate);
 leaf.add(cfg.layout.replacement_pointer).writePointer(modules.layout.getExportByName('li_lookup'));
 leaf.add(cfg.layout.original_pointer).writePointer(base.add(cfg.layout.original));
 const consumer=page.add(cfg.consumer.offset);consumer.writeByteArray(cfg.consumer.gate);
 consumer.add(cfg.consumer.replacement_pointer).writePointer(modules.consumer.getExportByName('li_single'));
 const originalJump=consumer.add(cfg.consumer.original_jump);
 originalJump.writeByteArray(batchJump(originalJump,base.add(cfg.consumer.original)));
 const hangar=page.add(cfg.hangar.offset);
 hangar.writeByteArray([0xff,0x25,0,0,0,0]);hangar.add(6).writePointer(modules.hangar.getExportByName('hangar_fused'));
 const fleetPatches=[];
 for(const site of cfg.fleet.sites){
  const relay=page.add(site.offset);
  relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(modules.hangar.getExportByName(site.export));
  const at=base.add(site.site),bytes=batchJump(at,relay);bytes[0]=0xe8;
  fleetPatches.push({at,before:site.before,bytes});
 }
 for(const site of cfg.fleet.walk){
  const relay=page.add(site.offset),at=base.add(site.site);
  relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(modules.hangar.getExportByName(site.export));
  const call=batchJump(at.add(site.prefix.length),relay);call[0]=0xe8;
  const bytes=[...site.prefix,...call];
  if(site.resume)bytes.push(...batchJump(at.add(bytes.length),base.add(site.resume)));
  if(bytes.length>site.before.length)throw Error('Fleet traversal block length');
  while(bytes.length<site.before.length)bytes.push(0x90);
  fleetPatches.push({at,before:site.before,bytes});
 }

 // Recheck current fleet state at each native iteration. The engine still owns
 // ordering, RNG slots, task dispatch, movement and maintenance deadlines.
 for(const site of cfg.fleet.admission){
  const relay=page.add(site.offset),at=base.add(site.site);
  relay.writeByteArray(site.gate);
  for(const [offset,rva] of site.pointers)relay.add(offset).writePointer(base.add(rva));
  const bytes=batchJump(at,relay);
  while(bytes.length<site.before.length)bytes.push(0x90);
  if(bytes.length!==site.before.length)throw Error('Fleet admission block length');
  fleetPatches.push({at,before:site.before,bytes});
 }

 const shipBegin=fleetPatches.length;
 for(const site of cfg.ship.sites){
  const relay=page.add(site.offset),at=base.add(site.site);
  relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(modules.hangar.getExportByName(site.export));
  const bytes=batchJump(at,relay);bytes[0]=0xe8;
  if(site.resume)bytes.push(...batchJump(at.add(bytes.length),base.add(site.resume)));
  if(bytes.length>site.before.length)throw Error('Ship maintenance block length');
  while(bytes.length<site.before.length)bytes.push(0x90);
  fleetPatches.push({at,before:site.before,bytes});
 }

 const shipEnd=fleetPatches.length;
 for(const site of cfg.summary.sites){
  const at=base.add(site.site),relay=page.add(site.offset);
  relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(modules.hangar.getExportByName(site.export));
  const call=batchJump(at.add(site.prefix.length),relay);if(!site.tail)call[0]=0xe8;
  const bytes=[...site.prefix,...call];
  if(site.resume)bytes.push(...batchJump(at.add(bytes.length),base.add(site.resume)));
  if(bytes.length>site.before.length)throw Error('Fleet summary block length');
  while(bytes.length<site.before.length)bytes.push(0x90);
  fleetPatches.push({at,before:site.before,bytes});
 }
 const economic=page.add(cfg.economic.offset);
 economic.writeByteArray([0xff,0x25,0,0,0,0]);economic.add(6).writePointer(modules.consumer.getExportByName('economic_add'));
 const economicPatches=cfg.economic.sites.map(s=>{
  const at=base.add(s.site),bytes=batchJump(at,economic);bytes[0]=0xe8;
  return {at,before:s.before,bytes};
 });
 const b=cfg.batch;
 const hook=gate(base,base.add(b.site),base.add(b.resume),base.add(b.description),
                 modules.batch.getExportByName('try_batch'),b.primary,b.saved,b.frame,true,page);
 patches.push({at:base.add(b.site),before:b.saved,bytes:hook.patch});
 const numericEnd=patches.length;
 for(const site of cfg.layout.sites){
  const at=base.add(site.site),bytes=batchJump(at,leaf);bytes[0]=0xe8;
  patches.push({at,before:site.before,bytes});
 } 
 const layoutEnd=patches.length;
 const at=base.add(cfg.consumer.site),bytes=batchJump(at,consumer);bytes[0]=0xe8;
 patches.push({at,before:cfg.consumer.before,bytes});
 const hangarSite=base.add(cfg.hangar.site),hangarCall=batchJump(hangarSite,hangar);hangarCall[0]=0xe8;
 patches.push({at:hangarSite,before:cfg.hangar.before,bytes:hangarCall});
 const hangarIndex=patches.length-1;
 const chosen=patches.filter((_,i)=>!cfg.omit169.includes(i<numericEnd?116:i<layoutEnd?115:i===hangarIndex?118:117));
 fleetPatches.forEach((p,i)=>{
    const service=i>=shipBegin&&i<shipEnd&&cfg.ship.sites[i-shipBegin].export==='ship97_service';
    if(!cfg.omit169.includes(service?119:118))chosen.push(p);
 });
 if(!cfg.omit169.includes(117))chosen.push(...economicPatches);
 return {base,page,modules,targets,patches:chosen,hook};
}
function modifierUnregister(table){
 return !!new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'uint8',['pointer'])(table);
}
function modifierRestore(prepared,applied,write,unregister){
 const failures=[];
 for(const p of applied.slice().reverse()){
  try{write(p.at,p.before.length,m=>m.writeByteArray(p.before));batchCheck(p.at,p.before);}
  catch(error){failures.push(String(error));}
 }
 // A failed restore may still branch into the page. Keep its unwind table,
 // modules, bindings and page alive until the owning startup job is closed.
 if(failures.length)throw Error('Modifier rollback incomplete: '+failures.join('; '));
 if(!unregister(prepared.hook.table))throw Error('Modifier unwind cleanup failed');
}
function modifierCommit(prepared,write=Memory.patchCode,unregister=modifierUnregister){
 const applied=[];
 modifierFailed.push(prepared);
 try{
  for(let i=0;i<prepared.patches.length;i++){
   if(!cfg.omit169.includes(116)&&i===2&&!batchNumericLoopReady(prepared.base,cfg.batch.numeric_sites,prepared.targets))
    throw Error('Modifier numeric dependency');
   const p=prepared.patches[i];applied.push(p);
   write(p.at,p.bytes.length,m=>m.writeByteArray(p.bytes));batchCheck(p.at,p.bytes);
  }
 }catch(error){
  try{modifierRestore(prepared,applied,write,unregister);}
  catch(restoreError){throw Error(String(restoreError)+'; '+error);}
  modifierFailed.pop();throw error;
 }
 modifierFailed.pop();return prepared;
}
// 4.6.1: compare the callable binding with the game's own capacity CALL.
// "capacity" also names numeric limits elsewhere; a port must not preserve this RVA.
function hangarCapacityCheck(base){
 const call=base.add(cfg.hangar.original+0x34c);
 if(call.readU8()!==0xe8 ||
    !call.add(5).add(call.add(1).readS32()).equals(base.add(cfg.hangar.capacity)))
  throw Error('Hangar capacity callable does not match native CALL');
}

function modifierInstall(base,load=Module.load,gate=prepareBatchGate,write=Memory.patchCode){
 hangarCapacityCheck(base);
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install modifier before simulation');
 const dead=batchBytes(base.add(cfg.summary.dead.site),5);
 if(![cfg.summary.dead.before,cfg.summary.dead.bytes].some(v=>v.every((b,i)=>b===dead[i])))throw Error('Changed prior discarded list patch');
 for(const guard of cfg.guards)batchCheck(base.add(guard.rva),guard.bytes);
 return modifierCommit(modifierPrepare(base,modifierModules(base,load),gate),write);
}
let modifierKeep;
if(!cfg.fixture){
 modifierKeep=modifierInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,economic_zero:true,sites:cfg.economic.sites.length+8+cfg.layout.sites.length+cfg.fleet.walk.length+cfg.fleet.admission.length+cfg.ship.sites.length+cfg.summary.sites.length,fleet_summaries:true,ship_maintenance_admission:true,fleet_monthly:true,hangar_update:true,exact_consumer_lookup:true,short_packet_route:true,exact_layout_buffers:true};}};
}
