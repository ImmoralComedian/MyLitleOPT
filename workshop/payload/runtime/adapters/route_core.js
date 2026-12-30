const routeConfig=cfg;
const routeEmitAccess=(()=>{const cfg=routeConfig.access;
// Leaf: no stack adjustment, calls, nonvolatile-register changes or shared cache.
function accessRel(from,to){
 const d=to.sub(from.add(4)).toInt32();
 if(!from.add(4).add(d).equals(to))throw new Error('Access displacement out of range');
 return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
}
function accessCheck(at,expected){
 const got=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==got[i]))throw new Error('Access instruction guard '+at);
}
function accessPrepare(base,page){
 const code=[],branches=[];
 const emit=s=>code.push(...s.split(' ').map(v=>parseInt(v,16)));
 const address=(opcode,target)=>{emit(opcode);code.push(...accessRel(page.add(code.length),target));};
 const fallback=()=>{branches.push(code.length);emit('00 00 00 00');};
 emit('48 8b 02 4c 8b 40 08'); // actual system virtual method
 address('4c 8d 0d',base.add(cfg.true_method));
 emit('4d 39 c8 0f 85');fallback(); // unknown methods keep all original side effects
 emit('8b 42 08 25 ff ff ff 00 3b 81 0c 02 00 00 0f 83');fallback();
 emit('4c 8b 81 00 02 00 00 41 0f b6 04 40'); // one access-byte read
 emit('24 0c 3c 04 0f 95 c0 c3'); // !bit2 || bit3
 const slow=code.length;
 address('e9',base.add(cfg.target)); // tail call, unchanged original entry and stack
 for(const offset of branches)code.splice(offset,4,...accessRel(page.add(offset),page.add(slow)));
 page.writeByteArray(code);
 return {page,code,slow};
}

return accessPrepare;})();
const routeEmitEdge=(()=>{const cfg=routeConfig.edge;
function edgeBytes(at,n){return Array.from(new Uint8Array(at.readByteArray(n)));}
function edgeCheck(at,bytes){if(edgeBytes(at,bytes.length).some((v,i)=>v!==bytes[i]))throw new Error('Edge guard '+at);}
function edgeRel(from,to){
 const d=to.sub(from.add(4)).toInt32();
 if(!from.add(4).add(d).equals(to))throw new Error('Edge displacement out of range');
 return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
}
function edgePrepare(base,page){
 const code=[],labels={},fixups=[];
 const emit=s=>code.push(...s.split(' ').map(v=>parseInt(v,16)));
 const branch=(op,label)=>{emit(op);fixups.push([code.length,label]);emit('00 00 00 00');};
 const address=(op,to)=>{emit(op);code.push(...edgeRel(page.add(code.length),to));};
 // RCX=from, RDX=to, R8=context stay intact until all fallback decisions are made.
 emit('49 3b 50 10');branch('0f 84','yes');
 emit('4d 8b 48 08 49 8b 81 28 2f 00 00 48 0f ba a0 80 00 00 00 31');branch('0f 82','yes');
 emit('41 8b 40 1c 83 e0 30 83 f8 30');branch('0f 84','frame');
 emit('48 85 c9');branch('0f 84','slow');emit('48 85 d2');branch('0f 84','slow');
 emit('48 8b 01');address('4c 8d 15',base.add(cfg.true_method));
 emit('4c 39 50 08');branch('0f 85','slow');
 emit('48 8b 02 4c 39 50 08');branch('0f 85','slow');
 emit('44 8b 51 08 41 81 e2 ff ff ff 00 44 8b 5a 08 41 81 e3 ff ff ff 00');
 emit('45 3b 91 0c 02 00 00');branch('0f 83','slow');
 emit('45 3b 99 0c 02 00 00');branch('0f 83','slow');
 emit('49 8b 81 00 02 00 00 46 0f b6 14 50 46 0f b6 1c 58 41 8b 40 1c');
 emit('a8 20');branch('0f 85','second');
 emit('41 83 e2 0c 41 83 fa 04');branch('0f 84','no');
 emit('a8 01');branch('0f 85','second');
 emit('41 83 e3 0c 41 83 fb 04');branch('0f 84','no');
 labels.second=code.length;
 emit('a8 11');branch('0f 85','frame');
 emit('45 21 da 41 f6 c2 04');branch('0f 85','no');
 labels.frame=code.length;
 // Construct the exact original frame only when its remaining logic is needed.
 code.push(...cfg.prolog);emit('49 8b e9 4c 8b f9');
 // A plain tail JMP is mistaken for an epilog by Windows while this frame is live.
 // A forced conditional transfer keeps normal frame unwinding at this instruction.
 emit('33 c0');address('0f 84',base.add(cfg.resume));emit('0f 0b');
 const frameEnd=code.length;
 labels.yes=code.length;emit('b0 01 c3');
 labels.no=code.length;emit('32 c0 c3');
 labels.slow=code.length;address('e9',base.add(cfg.target));
 for(const [offset,name] of fixups)code.splice(offset,4,...edgeRel(page.add(offset),page.add(labels[name])));
 if(code.length>=0x300)throw new Error('Edge code overlaps unwind data');
 page.writeByteArray(code);page.add(0x300).writeByteArray(cfg.unwind);
 const table=Memory.alloc(12);[labels.frame,frameEnd,0x300].forEach((v,i)=>table.add(i*4).writeU32(v));
 
 return {page,code,table,labels,frameEnd};
}

return edgePrepare;})();
const routeFailed=[];
function routeCheck(at,expected){
 const bytes=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((value,i)=>value!==bytes[i]))throw Error('Route guard '+at);
}
function routeCall(at,to){
 const delta=to.sub(at.add(5)).toInt32();
 if(!at.add(5).add(delta).equals(to))throw Error('Route displacement out of range');
 return [0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255];
}
function routeModule(base){
 const flightMode=cfg.flight137.mode,flightDiagnostics=cfg.flight137.diagnostics_default;
 if((flightMode!==0&&flightMode!==1)||typeof flightDiagnostics!=='boolean'||(!flightMode&&!flightDiagnostics))
  throw Error('Flight137 startup settings rejected');
 const module=Module.load(cfg.validation.native.path),target=module.getExportByName('validate_route');
 if(new NativeFunction(module.getExportByName('configure'),'uint',['pointer'])(base)!==1)
  throw Error('Route validation configuration failed');
 const lookup=new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer']);
 const owner=Memory.alloc(8);
 if(lookup(target,owner,ptr(0)).isNull()||!owner.readPointer().equals(module.base))throw Error('Route validation unwind missing');
 const reset=module.getExportByName('movement_reset'),leaf=cfg.movement.reset_leaf,range=Process.findRangeByAddress(reset);
 // Exact leaf body: no calls, stack adjustment or nonvolatile changes.
 if(!reset.equals(module.base.add(leaf.rva))||!range||range.protection!=='r-x'||!lookup(reset,owner,ptr(0)).isNull())throw Error('Movement leaf ownership');
 routeCheck(reset,leaf.bytes);
 const flight={};
 for(const name of ['flight137_phase','flight137_move','flight137_ship']){
  const entry=module.getExportByName(name);flight[name]=entry;
  if(lookup(entry,owner,ptr(0)).isNull()||!owner.readPointer().equals(module.base))throw Error('Flight137 unwind ownership '+name);
 }
 const binding=Memory.alloc(48);binding.writeU32(1);binding.add(4).writeU32(48);
 [base,...cfg.flight137.bindings.map(r=>base.add(r))].forEach((p,i)=>binding.add(8+i*8).writePointer(p));
 if(new NativeFunction(module.getExportByName('flight137_configure'),'uint',['pointer'])(binding)!==1)throw Error('Flight137 binding');
 if(new NativeFunction(module.getExportByName('flight137_mode'),'uint',['uint'])(flightMode)!==1)
  throw Error('Flight137 startup mode rejected');
 if(new NativeFunction(module.getExportByName('flight137_diagnostics'),'uint',['uint'])(flightDiagnostics?1:0)!==1)
  throw Error('Flight137 startup diagnostics rejected');
 return {module,target,reset,flight,binding};
}
function routeRegister(table,base){
 return !!new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'uint8',['pointer','uint','pointer'])(table,1,base);
}
function routeUnregister(table){
 return !!new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'uint8',['pointer'])(table);
}
function routePrepare(base,module,register=routeRegister){
 if(Process.pageSize<4096)throw Error('Route page size');
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x3ff00000});
 const access=routeEmitAccess(base,page),edge=routeEmitEdge(base,page.add(0x100)),relay=page.add(0x500);
 if(access.code.length>=0x100||cfg.edge.unwind.length>0x100)throw Error('Route page overlap');
 relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(module.target);
 const patches=cfg.scratch.patches.map(p=>({at:base.add(p.rva),before:p.before,bytes:p.after}));
 for(const [part,target] of [[cfg.access,access.page],[cfg.edge,edge.page],[cfg.validation,relay]]){
  for(const s of part.sites){const at=base.add(s.site);patches.push({at,before:s.before,bytes:routeCall(at,target)});}
 }
 const routeCount=patches.length;
 const resetRelay=page.add(0x520);resetRelay.writeByteArray([0xff,0x25,0,0,0,0]);resetRelay.add(6).writePointer(module.reset);
 if(cfg.movement.policy!=='ignore_route_danger')throw Error('Unknown movement policy');
 for(const s of cfg.movement.danger)patches.push({at:base.add(s.site),before:s.before,bytes:s.after});
 for(const s of cfg.movement.resets){
  const at=base.add(s.site),bytes=[...s.prefix,...routeCall(at.add(s.prefix.length),resetRelay)];
  if(bytes.length>s.size)throw Error('Movement reset patch bound');while(bytes.length<s.size)bytes.push(0x90);
  patches.push({at,before:s.before,bytes});
 }
 const dangerCount=cfg.movement.danger.length;
 let flightOffset=0x540;const flightRelays={};
 for(const s of cfg.flight137.sites){
  if(!flightRelays[s.export]){
   const relay=page.add(flightOffset);flightOffset+=0x20;
   if(flightOffset>=Process.pageSize)throw Error('Flight137 relay bounds');
   relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(module.flight[s.export]);flightRelays[s.export]=relay;
  }
  const at=base.add(s.site);patches.push({at,before:s.before,bytes:routeCall(at,flightRelays[s.export])});
 }
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Route page protection');
 if(!register(edge.table,edge.page))throw Error('Route unwind registration failed');
 return {base,page,module,access,edge,relay,patches:patches.filter((_,i)=>!cfg.omit169.includes(i<routeCount?52:i<routeCount+dangerCount?53:54))};
}
function routeRestore(prepared,applied,write,unregister){
 const failures=[];
 for(const p of applied.slice().reverse()){
  try{write(p.at,p.before.length,m=>m.writeByteArray(p.before));routeCheck(p.at,p.before);}
  catch(error){failures.push(String(error));}
 }
 if(failures.length)throw Error('Route rollback incomplete: '+failures.join('; '));
 if(!unregister(prepared.edge.table))throw Error('Route unwind cleanup failed');
}
function routeCommit(prepared,write=Memory.patchCode,unregister=routeUnregister){
 const applied=[];routeFailed.push(prepared);
 try{
  for(const p of prepared.patches){
   applied.push(p);write(p.at,p.bytes.length,m=>m.writeByteArray(p.bytes));routeCheck(p.at,p.bytes);
  }
 }catch(error){
  try{routeRestore(prepared,applied,write,unregister);}
  catch(restoreError){throw Error(String(restoreError)+'; '+error);}
  routeFailed.pop();throw error;
 }
 routeFailed.pop();return prepared;
}
function routeInstall(base,load=routeModule,write=Memory.patchCode){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install route core before simulation');
 for(const guard of cfg.guards)routeCheck(base.add(guard.rva),guard.bytes);
 return routeCommit(routePrepare(base,load(base)),write);
}
let routeKeep;
if(!cfg.fixture){
 if(Process.arch!=='x64')throw Error('Route core requires x64');
 routeKeep=routeInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:33,flight137_mode:cfg.flight137.mode,phases:cfg.phases};}};
}
