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
// Native RBP-based dynamic frame is unchanged. Save all volatile data around
// the membership query, including XMM0..5; branch flags are dead at both exits.
function casus98Prepare(base,spec,target){
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x30000000});
 const rva=page.sub(base).toUInt32();if(!base.add(rva).equals(page))throw Error('Casus unwind range');
 const code=[],labels={},fix=[];
 const emit=(...b)=>code.push(...b),u32=n=>[n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];
 const imm=p=>{const b=Memory.alloc(8);b.writePointer(p);return Array.from(new Uint8Array(b.readByteArray(8)));};
 const branch=(op,name)=>{emit(...op);fix.push({at:code.length,name});emit(0,0,0,0);};
 const jump=r=>emit(0xff,0x25,0,0,0,0,...imm(base.add(r)));
 const regs=[[0x48,0x44,0x20],[0x48,0x4c,0x28],[0x48,0x54,0x30],
  [0x4c,0x44,0x38],[0x4c,0x4c,0x40],[0x4c,0x54,0x48],[0x4c,0x5c,0x50]];
 emit(0x48,0x81,0xec,0xc0,0,0,0);
 for(const [rex,mod,off] of regs)emit(rex,0x89,mod,0x24,off);
 for(let i=0;i<6;i++)emit(0xf3,0x0f,0x7f,0x84+i*8,0x24,...u32(0x60+i*16));
 emit(0x48,0x8b,0x4d,0x18,0x8b,0x55,0x24,0x49,0x89,0xf8,0x49,0x89,0xd9,
  0x48,0xb8,...imm(target),0xff,0xd0,0x84,0xc0);
 branch([0x0f,0x85],'found');
 function restore(){
  for(let i=0;i<6;i++)emit(0xf3,0x0f,0x6f,0x84+i*8,0x24,...u32(0x60+i*16));
  for(const [rex,mod,off] of regs)emit(rex,0x8b,mod,0x24,off);
  emit(0x48,0x81,0xc4,0xc0,0,0,0);
 }
 restore();jump(spec.continuation);labels.found=code.length;restore();jump(spec.skip);
 for(const f of fix){const d=labels[f.name]-f.at-4;code.splice(f.at,4,...u32(d));}
 if(code.length>640)throw Error('Casus gate bound');page.writeByteArray(code);
 const frame=spec.frame.slice();frame[0]&=7;
 page.add(768).writeByteArray([0x21,0,0,spec.frame[3]]);page.add(832).writeByteArray(frame);
 [spec.primary[0],spec.primary[1],rva+832].forEach((n,i)=>page.add(772+4*i).writeU32(n));
 const table=Memory.alloc(12);[rva,rva+code.length,rva+768].forEach((n,i)=>table.add(i*4).writeU32(n));
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Casus RX');
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'bool',['pointer','uint','pointer']);
 const del=new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'bool',['pointer']);
 if(!add(table,1,base))throw Error('Casus unwind registration');
 const at=base.add(spec.site),delta=page.sub(at.add(5)).toInt32();
 if(!at.add(5).add(delta).equals(page)){del(table);throw Error('Casus jump range');}
 const after=[0xe9,...u32(delta)];while(after.length<spec.before.length)after.push(0x90);
 return {page,table,code,rva:spec.site,before:spec.before,after,registered:true,
  unregister(){if(this.registered){if(!del(table))throw Error('Casus unwind removal');this.registered=false;}}};
}
// CALL replacement for a single MOV. Preserve every live volatile register;
// flags are dead before the following CMP. Own unwind data covers the call.
function catalog104Prepare(base,spec,fn){
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x30000000});
 const rva=page.sub(base).toUInt32();if(!base.add(rva).equals(page))throw Error('Catalog unwind range');
 const code=[],emit=(...b)=>code.push(...b);
 const imm=Memory.alloc(8);imm.writePointer(fn);
 emit(0x48,0x81,0xec,0xc8,0,0,0);
 for(const [rex,mod,offset] of [[0x48,0x4c,0x20],[0x48,0x54,0x28],[0x4c,0x44,0x30],[0x4c,0x4c,0x38],[0x4c,0x54,0x40],[0x4c,0x5c,0x48]])emit(rex,0x89,mod,0x24,offset);
 for(let i=0;i<6;i++)emit(0xf3,0x0f,0x7f,0x84+i*8,0x24,0x50+i*16,0,0,0);
 emit(0x48,0xb8,...new Uint8Array(imm.readByteArray(8)),0xff,0xd0);
 for(let i=0;i<6;i++)emit(0xf3,0x0f,0x6f,0x84+i*8,0x24,0x50+i*16,0,0,0);
 for(const [rex,mod,offset] of [[0x48,0x4c,0x20],[0x48,0x54,0x28],[0x4c,0x44,0x30],[0x4c,0x4c,0x38],[0x4c,0x54,0x40],[0x4c,0x5c,0x48]])emit(rex,0x8b,mod,0x24,offset);
 emit(0x48,0x81,0xc4,0xc8,0,0,0,0xc3);
 if(code.length>512)throw Error('Catalog relay bound');page.writeByteArray(code);
 page.add(768).writeByteArray([1,7,2,0,7,1,25,0]); // UWOP_ALLOC_LARGE:25*8
 const table=Memory.alloc(12);[rva,rva+code.length,rva+768].forEach((v,i)=>table.add(i*4).writeU32(v));
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Catalog RX protection');
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'bool',['pointer','uint','pointer']);
 const remove=new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'bool',['pointer']);
 if(!add(table,1,base))throw Error('Catalog unwind registration');
 const at=base.add(spec.site),delta=page.sub(at.add(5)).toInt32();
 if(!at.add(5).add(delta).equals(page)){remove(table);throw Error('Catalog call range');}
 return {page,table,code,rva:spec.site,before:spec.before,after:[0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255,0x90,0x90],registered:true,
 unregister(){if(this.registered){if(!remove(table))throw Error('Catalog unwind removal');this.registered=false;}}};
}

// CALL replaces the contract lottery's JGE. The annual admission function
// returns skip/run/native-condition. Preserve flags, volatile GPRs and XMM0..5.
function nomads106Prepare(base,spec,fn){
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x40000000),maxDistance:0x30000000});
 const rva=page.sub(base).toUInt32();if(!base.add(rva).equals(page))throw Error('Nomads unwind range');
 const code=[],labels={},fix=[],emit=(...v)=>code.push(...v),u32=n=>[n&255,(n>>>8)&255,(n>>>16)&255,(n>>>24)&255];
 const imm=p=>{const b=Memory.alloc(8);b.writePointer(p);return Array.from(new Uint8Array(b.readByteArray(8)));};
 const branch=(opcode,label)=>{emit(...opcode);fix.push({at:code.length,label});emit(0,0,0,0);};
 const regs=[[0x48,0x44,0x20],[0x48,0x4c,0x28],[0x48,0x54,0x30],[0x4c,0x44,0x38],[0x4c,0x4c,0x40],[0x4c,0x54,0x48],[0x4c,0x5c,0x50]];
 emit(0x9c,0x48,0x81,0xec,0xd0,0,0,0);
 for(const [rex,mod,off] of regs)emit(rex,0x89,mod,0x24,off);
 for(let i=0;i<6;i++)emit(0xf3,0x0f,0x7f,0x84+i*8,0x24,...u32(0x60+i*16));
 emit(0x48,0x89,0xe9,0x48,0xb8,...imm(fn),0xff,0xd0,0x83,0xf8,1);branch([0x0f,0x84],'restore');
 emit(0x85,0xc0);branch([0x0f,0x84],'skip');
 // Original signed JGE is true iff SF equals OF in the saved flags.
 emit(0x48,0x8b,0x8c,0x24,0xd0,0,0,0,0x48,0x89,0xc8,0x48,0xc1,0xe8,4,0x48,0x31,0xc1,0xf7,0xc1,0x80,0,0,0);
 branch([0x0f,0x85],'restore');labels.skip=code.length;
 emit(0x48,0xb8,...imm(base.add(spec.skip)),0x48,0x89,0x84,0x24,0xd8,0,0,0);
 labels.restore=code.length;
 for(let i=0;i<6;i++)emit(0xf3,0x0f,0x6f,0x84+i*8,0x24,...u32(0x60+i*16));
 for(const [rex,mod,off] of regs)emit(rex,0x8b,mod,0x24,off);
 emit(0x48,0x8d,0xa4,0x24,0xd0,0,0,0,0x9d,0xc3);
 for(const f of fix)code.splice(f.at,4,...u32(labels[f.label]-f.at-4));
 if(code.length>640)throw Error('Nomads relay bound');page.writeByteArray(code);
 // One flags push plus 208-byte allocation. This is an ordinary called frame.
 page.add(768).writeByteArray([1,8,3,0,8,1,26,0,1,2,0,0]);
 const table=Memory.alloc(12);[rva,rva+code.length,rva+768].forEach((v,i)=>table.add(i*4).writeU32(v));
 if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Nomads RX');
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'bool',['pointer','uint','pointer']);
 const remove=new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'bool',['pointer']);
 if(!add(table,1,base))throw Error('Nomads unwind registration');
 const at=base.add(spec.site),delta=page.sub(at.add(5)).toInt32();
 if(!at.add(5).add(delta).equals(page)){remove(table);throw Error('Nomads call range');}
 return {page,table,code,rva:spec.site,before:spec.before,after:[0xe8,...u32(delta),0x90],registered:true,
  unregister(){if(this.registered){if(!remove(table))throw Error('Nomads unwind removal');this.registered=false;}}};
}

// Startup transaction. Native annual state shares the existing world reset epoch.
const communityBase=Process.getModuleByName('stellaris.exe').base;
function communityCheck(at,expected){
    if(!expected.length)throw Error('Community empty guard');
    const got=new Uint8Array(at.readByteArray(expected.length));
    if(expected.some((v,i)=>v!==got[i]))throw Error('Community guard '+at);
}
const opinionKeep={bindings:null,original:null,listeners:[],attempted:false};
const visibilityKeep={gate:null,bindings:null};
const megaKeep={bindings:null,attempted:false};
const designKeep={bindings:null,originals:[],attempted:[]};
const nomadsKeep={bindings:null,originals:[],attempted:[],gate:null};
const federationKeep={bindings:null,originals:[],attempted:[]};
const megacorpKeep={bindings:null,originals:[],attempted:[],catalog:null};
const ideology130Keep={originals:[],attempted:[],bindings:null};
const fixed124Keep={originals:[],attempted:[],bindings:null};
const omni136Keep={originals:[],attempted:[],bindings:null};
const economy138Keep={originals:[],attempted:[],bindings:null};
const paragonsKeep={bindings:null,originals:[],attempted:[]};
const utopiaKeep={bindings:null,originals:[],attempted:[]};
const willpowerKeep={bindings:null,originals:[],attempted:[]};
const factionKeep={bindings:null,originals:[],attempted:[]};
const casusKeep={gate:null,bindings:null,originals:[],attempted:[]};
const intelKeep={bindings:null,originals:[],attempted:[]};
if(!communityBase.add(cfg.opinion.manager).readPointer().isNull())
    throw Error('Install diplomacy before worker creation');
const communityWorld=communityBase.add(cfg.opinion.world).readPointer();
if(!communityWorld.isNull()&&communityWorld.add(0xa0).readU8()===1)
    throw Error('Install diplomacy before simulation');
for(const g of [...cfg.guards,...cfg.ideology130.entries.map(e=>({rva:e.rva,bytes:e.before})),...cfg.opinion.guards,...cfg.intel.guards,...cfg.visibility.guards,...cfg.casus.guards,...cfg.factions.guards,...cfg.willpower.guards,...cfg.utopia.guards,...cfg.paragons.guards,...cfg.fixed124.guards,...cfg.fixed124.entries.map(e=>({rva:e.rva,bytes:e.before})),...cfg.megacorp.guards,...cfg.federations.guards,...cfg.nomads.guards,...cfg.design.guards,...cfg.mega.guards])communityCheck(communityBase.add(g.rva),g.bytes);
for(const table of cfg.utopia.tables){
    if(!communityBase.add(table.rva).readPointer().equals(communityBase.add(table.target)))
        throw Error('Community table guard '+communityBase.add(table.rva));
}
for(const table of [...cfg.paragons.tables,...cfg.fixed124.tables]){
    if(!communityBase.add(table.rva).readPointer().equals(communityBase.add(table.target)))throw Error('Paragons table guard');
}
for(const t of cfg.megacorp.tables)if(!communityBase.add(t.rva).readPointer().equals(communityBase.add(t.target)))throw Error('MegaCorp table guard');
for(const t of cfg.nomads.tables)if(!communityBase.add(t.rva).readPointer().equals(communityBase.add(t.target)))throw Error('Nomads table guard');
for(const t of cfg.design.tables)if(!communityBase.add(t.rva).readPointer().equals(communityBase.add(t.target)))throw Error('Design table guard');
for(const t of cfg.mega.tables)if(!communityBase.add(t.rva).readPointer().equals(communityBase.add(t.target)))throw Error('Mega type table guard');
for(const s of cfg.sites)communityCheck(communityBase.add(s.rva),s.before);
// Numeric117 already owns two additive-consumer CALLs. Validate either the
// untouched native instruction or that exact installed module's relay.
for(const d of cfg.economy138.dependencies){
 const at=communityBase.add(d.site),got=new Uint8Array(at.readByteArray(5));
 if(d.before.every((v,i)=>v===got[i]))continue;
 if(got[0]!==0xe8)throw Error('Economy138 numeric dependency opcode');
 const relay=at.add(5).add(at.add(1).readS32());
 communityCheck(relay,[0xff,0x25,0,0,0,0]);
 const dependency=Process.getModuleByName(d.dll);
 if(!relay.add(6).readPointer().equals(dependency.getExportByName(d.export)))
  throw Error('Economy138 numeric dependency target');
}
const communityModule=Module.load(cfg.native.path),communityBindings=Memory.alloc(32);
function communityExport(name){
    const target=communityModule.getExportByName(name);
    if(Process.findRangeByAddress(target)?.protection!=='r-x')throw Error('Community export must be RX');
    return target;
}
communityBindings.writeU32(1);communityBindings.add(4).writeU32(32);
cfg.bindings.forEach((rva,i)=>communityBindings.add(8+i*8).writePointer(communityBase.add(rva)));
if(new NativeFunction(communityExport('configure'),'uint',['pointer'])(communityBindings)!==1)
    throw Error('Community configure rejected');
// Annual fleet bill shares the existing lifecycle epoch; no extra reset hook.
const levyBindings=Memory.alloc(80),levyRaw=cfg.levy119.bindings.map(r=>communityBase.add(r));
const levyValues=[...levyRaw.slice(0,6),new NativeFunction(Module.getGlobalExportByName('GetProcessHeap'),'pointer',[])(),
 Module.getGlobalExportByName('HeapAlloc'),Module.getGlobalExportByName('HeapFree'),levyRaw[6]];
levyValues.forEach((v,i)=>levyBindings.add(i*8).writePointer(v));
if(new NativeFunction(communityExport('levy119_configure'),'uint',['pointer','uint'])(levyBindings,10)!==1)
 throw Error('Annual fleet bill configure rejected');
const levyImage=Memory.alloc(8);
if(new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer'])(communityExport('levy119_phase'),levyImage,ptr(0)).isNull()||!levyImage.readPointer().equals(communityModule.base))
 throw Error('Annual fleet bill unwind');
const communityPage=Memory.alloc(Process.pageSize,{near:communityBase.add(cfg.sites[0].rva),maxDistance:0x3fff0000});
const communityChanges=cfg.sites.map((s,i)=>{
    if(s.after)return s;
    const relay=communityPage.add(i*32),prefix=s.prefix??[];
    relay.writeByteArray([...prefix,0xff,0x25,0,0,0,0]);
    relay.add(prefix.length+6).writePointer(communityExport(s.export));
    const from=communityBase.add(s.rva+5),delta=relay.sub(from).toInt32();
    if(!from.add(delta).equals(relay))throw Error('Community thunk range');
    return {...s,after:[s.opcode??0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255]};
 }).filter((_,i)=>!cfg.omit169.includes([74,74,74,74,74,78,78,78,73,77,81,81,83,83,61,61][i]));
if(cfg.sites.length*32>Process.pageSize)throw Error('Community relay capacity');
if(!Memory.protect(communityPage,Process.pageSize,'r-x'))throw Error('Community code protection');
const communityApplied=[];
try{
    // Install only before workers. Every entry replacement belongs to rollback.
    for(const target of cfg.economy138.entries){
        economy138Keep.attempted.push(target.rva);
        economy138Keep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    const economy138Bindings=Memory.alloc(120);economy138Keep.bindings=economy138Bindings;
    economy138Bindings.writeU32(3);economy138Bindings.add(4).writeU32(120);
    [communityBase,Module.getGlobalExportByName('GetCurrentThreadId'),
     ...cfg.economy138.groups.flatMap((g,i)=>[economy138Keep.originals[i],...g[1].slice(1).map(r=>communityBase.add(r))])]
     .forEach((p,i)=>economy138Bindings.add(8+i*8).writePointer(p));
    if(new NativeFunction(communityExport('economy138_configure'),'uint',['pointer'])(economy138Bindings)!==1)
        throw Error('Economy138 configure rejected');
    if(!Number.isInteger(cfg.mask169)||cfg.mask169<0||cfg.mask169>8191||typeof cfg.ordinary169!=='boolean'||typeof cfg.sight169!=='boolean'||
       new NativeFunction(communityExport('selection169_start'),'uint',['uint','uint'])(cfg.mask169,Number(cfg.sight169))!==1)
        throw Error('Settings profile admission');
    if(new NativeFunction(communityExport('economy138_mode'),'uint',['uint'])(cfg.economy138.mode)!==1)
        throw Error('Economy138 mode rejected');

    for(const target of cfg.omniscience136.entries){
        omni136Keep.attempted.push(target.rva);
        omni136Keep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    omni136Keep.bindings=Memory.alloc(72);
    omni136Keep.bindings.writeU32(1);omni136Keep.bindings.add(4).writeU32(72);
    [communityBase,...omni136Keep.originals,...cfg.omniscience136.bindings.map(r=>communityBase.add(r))]
        .forEach((p,i)=>omni136Keep.bindings.add(8+i*8).writePointer(p));
    if(new NativeFunction(communityExport('omniscience136_configure'),'uint',['pointer'])(omni136Keep.bindings)!==1)
        throw Error('Omniscience136 configure rejected');
    const knowledgeBindings=Memory.alloc(104);
    knowledgeBindings.writeU32(1);knowledgeBindings.add(4).writeU32(104);
    [communityBase,...cfg.knowledge134.bindings.map(r=>communityBase.add(r)),
     Module.getGlobalExportByName('VirtualAlloc'),Module.getGlobalExportByName('VirtualFree'),
     Module.getGlobalExportByName('GetCurrentThreadId')]
     .forEach((p,i)=>knowledgeBindings.add(8+i*8).writePointer(p));
    if(new NativeFunction(communityExport('knowledge134_configure'),'uint',['pointer'])(knowledgeBindings)!==1)
     throw Error('Knowledge134 configure rejected');
    if(new NativeFunction(communityExport('knowledge134_mode'),'uint',['uint'])(cfg.knowledge134.mode)!==1)
     throw Error('Knowledge134 mode rejected');
    visibilityKeep.bindings=Memory.alloc(48);
    visibilityKeep.bindings.writeU32(1);visibilityKeep.bindings.add(4).writeU32(48);
    [communityBase,...cfg.visibility.bindings.map(r=>communityBase.add(r)),
     Module.getGlobalExportByName('VirtualAlloc'),Module.getGlobalExportByName('VirtualFree')]
      .forEach((p,i)=>visibilityKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('visibility_configure'),'uint',['pointer'])(visibilityKeep.bindings)!==1)
        throw Error('Visibility configure rejected');
    communityCheck(communityBase.add(cfg.visibility.gate.site),cfg.visibility.gate.before);
    visibilityKeep.gate=maintenance96Prepare(communityBase,cfg.visibility.gate,communityExport('visibility_update'));
    if(!cfg.omit169.includes(73))communityChanges.push({...visibilityKeep.gate,rva:cfg.visibility.gate.site});
    casusKeep.gate=casus98Prepare(communityBase,cfg.casus.gate,communityExport('casus_local'));
    if(!cfg.omit169.includes(77))communityChanges.push(casusKeep.gate);
    for(const s of communityChanges){
        communityApplied.push(s);
        Memory.patchCode(communityBase.add(s.rva),s.after.length,p=>p.writeByteArray(s.after));
        communityCheck(communityBase.add(s.rva),s.after);
    }
    const op=cfg.opinion;
    const evaluate=communityExport('opinion_evaluate'),reset=communityExport('opinion_reset');
    const configure=new NativeFunction(communityExport('opinion_configure'),'uint',['pointer']);
    opinionKeep.bindings=Memory.alloc(56);
    opinionKeep.bindings.writeU32(1);opinionKeep.bindings.add(4).writeU32(56);
    [op.world,op.countries,op.profiling,op.scope_vtable].forEach((r,i)=>
        opinionKeep.bindings.add(16+i*8).writePointer(communityBase.add(r)));
    opinionKeep.bindings.add(48).writeU32(op.interval_days);
    opinionKeep.bindings.add(52).writeU32(op.capacity);
    opinionKeep.attempted=true;
    opinionKeep.original=Interceptor.replaceFast(communityBase.add(op.entry),evaluate);
    opinionKeep.bindings.add(8).writePointer(opinionKeep.original);
    if(configure(opinionKeep.bindings)!==1)throw Error('Opinion configure rejected');
    for(const target of op.resets)
        opinionKeep.listeners.push(Interceptor.attach(communityBase.add(target.rva),{onEnter:reset}));
    if(!cfg.omit169.includes(78)){
    const iq=cfg.intel;
    for(const target of iq.entries){
        // Worker gate remains held. Record attempts before every mutation.
        const replacement=communityExport(target.export);
        intelKeep.attempted.push(target.rva);
        intelKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),replacement));
    }
    intelKeep.bindings=Memory.alloc(96);
    intelKeep.bindings.writeU32(1);intelKeep.bindings.add(4).writeU32(96);
    const raw=iq.bindings.map(r=>communityBase.add(r));
    const values=[raw[0],intelKeep.originals[0],raw[1],raw[2],raw[3],raw[4],raw[5],raw[6],
                  intelKeep.originals[1],intelKeep.originals[2],intelKeep.originals[3]];
    values.forEach((p,i)=>intelKeep.bindings.add(8+i*8).writePointer(p));
    if(new NativeFunction(communityExport('intel_configure'),'uint',['pointer'])(intelKeep.bindings)!==1)
        throw Error('Intelligence configure rejected');
    }
    if(!cfg.omit169.includes(77)){
    for(const target of cfg.casus.entries){
        casusKeep.attempted.push(target.rva);
        casusKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    casusKeep.bindings=Memory.alloc(48);casusKeep.bindings.writeU32(1);casusKeep.bindings.add(4).writeU32(48);
    [communityBase,...casusKeep.originals.slice(0,3),Module.getGlobalExportByName('GetCurrentThreadId')]
      .forEach((p,i)=>casusKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('casus_configure'),'uint',['pointer'])(casusKeep.bindings)!==1)
        throw Error('Casus configure rejected');
    }
    for(const target of cfg.factions.entries){
        factionKeep.attempted.push(target.rva);
        factionKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    factionKeep.bindings=Memory.alloc(64);factionKeep.bindings.writeU32(1);factionKeep.bindings.add(4).writeU32(64);
    [communityBase,...factionKeep.originals].forEach((p,i)=>factionKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('faction_configure'),'uint',['pointer'])(factionKeep.bindings)!==1)
        throw Error('Faction configure rejected');
    if(!cfg.omit169.includes(81)){
    for(const target of cfg.willpower.entries){
        willpowerKeep.attempted.push(target.rva);
        willpowerKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    willpowerKeep.bindings=Memory.alloc(120);willpowerKeep.bindings.writeU32(1);willpowerKeep.bindings.add(4).writeU32(120);
    [communityBase,...willpowerKeep.originals,...cfg.willpower.bindings.map(r=>communityBase.add(r))]
        .forEach((p,i)=>willpowerKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('willpower_configure'),'uint',['pointer'])(willpowerKeep.bindings)!==1)
        throw Error('Willpower configure rejected');
    }
    if(!cfg.omit169.includes(86)){
    for(const target of cfg.utopia.entries){
        utopiaKeep.attempted.push(target.rva);
        utopiaKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    utopiaKeep.bindings=Memory.alloc(80);utopiaKeep.bindings.writeU32(1);utopiaKeep.bindings.add(4).writeU32(80);
    [communityBase,...utopiaKeep.originals,...cfg.utopia.bindings.map(r=>communityBase.add(r))]
        .forEach((p,i)=>utopiaKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('utopia_configure'),'uint',['pointer'])(utopiaKeep.bindings)!==1)
        throw Error('Utopia configure rejected');
    }
    for(const target of cfg.paragons.entries){
        paragonsKeep.attempted.push(target.rva);
        paragonsKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    paragonsKeep.bindings=Memory.alloc(96);paragonsKeep.bindings.writeU32(1);paragonsKeep.bindings.add(4).writeU32(96);
    [communityBase,...paragonsKeep.originals,...cfg.paragons.bindings.map(r=>communityBase.add(r))]
        .forEach((p,i)=>paragonsKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('paragons_configure'),'uint',['pointer'])(paragonsKeep.bindings)!==1)throw Error('Paragons configure rejected');
    for(const target of cfg.fixed124.entries){
        fixed124Keep.attempted.push(target.rva);
        fixed124Keep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    fixed124Keep.bindings=Memory.alloc(15*8);
    fixed124Keep.originals.forEach((p,i)=>fixed124Keep.bindings.add(i*8).writePointer(p));
    if(new NativeFunction(communityExport('fixed124_configure'),'uint',['pointer','uint'])(fixed124Keep.bindings,15)!==1)throw Error('Fixed AI configure rejected');
    for(const target of cfg.ideology130.entries){
        ideology130Keep.attempted.push(target.rva);
        ideology130Keep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    ideology130Keep.bindings=Memory.alloc(16);
    ideology130Keep.originals.forEach((p,i)=>ideology130Keep.bindings.add(i*8).writePointer(p));
    if(new NativeFunction(communityExport('ideology130_configure'),'uint',['pointer','uint'])(ideology130Keep.bindings,2)!==1)throw Error('AI ideology configure');
    if(!cfg.omit169.includes(83)){
    for(const target of cfg.megacorp.entries){
        megacorpKeep.attempted.push(target.rva);
        megacorpKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    megacorpKeep.bindings=Memory.alloc(56);megacorpKeep.bindings.writeU32(1);megacorpKeep.bindings.add(4).writeU32(56);
    [communityBase,...megacorpKeep.originals,...cfg.megacorp.bindings.map(r=>communityBase.add(r))]
        .forEach((p,i)=>megacorpKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('megacorp_configure'),'uint',['pointer'])(megacorpKeep.bindings)!==1)throw Error('MegaCorp configure rejected');
    megacorpKeep.catalog=catalog104Prepare(communityBase,cfg.megacorp.catalog,communityExport('megacorp_buildings'));
    communityApplied.push(megacorpKeep.catalog);
    Memory.patchCode(communityBase.add(megacorpKeep.catalog.rva),megacorpKeep.catalog.after.length,p=>p.writeByteArray(megacorpKeep.catalog.after));
    communityCheck(communityBase.add(megacorpKeep.catalog.rva),megacorpKeep.catalog.after);
    }
    if(!cfg.omit169.includes(82)){
    for(const target of cfg.federations.entries){
        federationKeep.attempted.push(target.rva);
        federationKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    federationKeep.bindings=Memory.alloc(48);federationKeep.bindings.writeU32(1);federationKeep.bindings.add(4).writeU32(48);
    [communityBase,...federationKeep.originals].forEach((p,i)=>federationKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('federations_configure'),'uint',['pointer'])(federationKeep.bindings)!==1)throw Error('Federations configure rejected');
    }
    if(!cfg.omit169.includes(84)){
    for(const target of cfg.nomads.entries){
        nomadsKeep.attempted.push(target.rva);
        nomadsKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    nomadsKeep.bindings=Memory.alloc(48);nomadsKeep.bindings.writeU32(1);nomadsKeep.bindings.add(4).writeU32(48);
    [communityBase,...nomadsKeep.originals].forEach((p,i)=>nomadsKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('nomads_configure'),'uint',['pointer'])(nomadsKeep.bindings)!==1)throw Error('Nomads configure rejected');
    communityCheck(communityBase.add(cfg.nomads.gate.site),cfg.nomads.gate.before);
    nomadsKeep.gate=nomads106Prepare(communityBase,cfg.nomads.gate,communityExport('nomads_contract_due'));
    communityApplied.push(nomadsKeep.gate);
    Memory.patchCode(communityBase.add(nomadsKeep.gate.rva),nomadsKeep.gate.after.length,p=>p.writeByteArray(nomadsKeep.gate.after));
    communityCheck(communityBase.add(nomadsKeep.gate.rva),nomadsKeep.gate.after);
    }
    for(const target of cfg.design.entries){
        designKeep.attempted.push(target.rva);
        designKeep.originals.push(Interceptor.replaceFast(communityBase.add(target.rva),communityExport(target.export)));
    }
    designKeep.bindings=Memory.alloc(40);designKeep.bindings.writeU32(1);designKeep.bindings.add(4).writeU32(40);
    [communityBase,...designKeep.originals,Module.getGlobalExportByName('GetCurrentThreadId')].forEach((p,i)=>designKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('design_configure'),'uint',['pointer'])(designKeep.bindings)!==1)throw Error('Design configure rejected');
    if(!cfg.omit169.includes(87)){
    megaKeep.bindings=Memory.alloc(24);megaKeep.bindings.writeU32(1);megaKeep.bindings.add(4).writeU32(24);
    [communityBase,communityBase.add(cfg.mega.original)].forEach((p,i)=>megaKeep.bindings.add(8+8*i).writePointer(p));
    if(new NativeFunction(communityExport('mega110_configure'),'uint',['pointer'])(megaKeep.bindings)!==1)throw Error('Mega type configure rejected');
    megaKeep.attempted=true;
    Memory.patchCode(communityBase.add(cfg.mega.slot),8,p=>p.writePointer(communityExport(cfg.mega.export)));
    if(!communityBase.add(cfg.mega.slot).readPointer().equals(communityExport(cfg.mega.export)))throw Error('Mega type publication');
    }
    Interceptor.flush();
}catch(error){
    const failures=[];
    for(const rva of economy138Keep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }

    if(megaKeep.attempted){try{
        Memory.patchCode(communityBase.add(cfg.mega.slot),8,p=>p.writePointer(communityBase.add(cfg.mega.original)));
        if(!communityBase.add(cfg.mega.slot).readPointer().equals(communityBase.add(cfg.mega.original)))throw Error('Mega type restore');
    }catch(e){failures.push(String(e));}}

    for(const rva of designKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of nomadsKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of federationKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of megacorpKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    if(megacorpKeep.catalog)try{megacorpKeep.catalog.unregister();}catch(e){failures.push(String(e));}
    for(const rva of ideology130Keep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of fixed124Keep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of paragonsKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of utopiaKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of willpowerKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of factionKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of casusKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const rva of intelKeep.attempted.slice().reverse()){
        try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const listener of opinionKeep.listeners.slice().reverse()){
        try{listener.detach();}catch(e){failures.push(String(e));}
    }
    if(opinionKeep.attempted){
        try{Interceptor.revert(communityBase.add(cfg.opinion.entry));}catch(e){failures.push(String(e));}
    }
    for(const s of communityApplied.slice().reverse()){
        try{
            Memory.patchCode(communityBase.add(s.rva),s.before.length,p=>p.writeByteArray(s.before));
            communityCheck(communityBase.add(s.rva),s.before);
        }catch(e){failures.push(String(e));}
    }
    if(!failures.length&&nomadsKeep.gate){try{nomadsKeep.gate.unregister();}catch(e){failures.push(String(e));}}
    if(!failures.length&&casusKeep.gate){try{casusKeep.gate.unregister();}catch(e){failures.push(String(e));}}
    for(const rva of omni136Keep.attempted.slice().reverse()){try{Interceptor.revert(communityBase.add(rva));}catch(e){failures.push(String(e));}}
    if(!failures.length&&visibilityKeep.gate){try{visibilityKeep.gate.unregister();}catch(e){failures.push(String(e));}}
    try{Interceptor.flush();}catch(e){failures.push(String(e));}
    if(failures.length)throw Error(String(error)+'; rollback: '+failures.join('; '));
    throw error;
}
rpc.exports={ready(){return {installed:true,economy138_mode:cfg.economy138.mode,economy138_maximum_age_days:1800,economy138_double_buffer:true,ai_omniscience:cfg.sight169,ordinary_balance:cfg.ordinary169,player_cloaking_native:true,native_sensor_sharing:true,knowledge134_mode:cfg.knowledge134.mode,knowledge134_ai_full_days:360,knowledge134_incremental:true,knowledge134_double_buffer:true,ai_ideology_year:10,ai_ideology_founder_chance:cfg.found169?30:0,ai_faction_politics:cfg.ordinary169,sites:cfg.omniscience136.entries.length+cfg.ideology130.entries.length+cfg.fixed124.entries.length+cfg.sites.length+3+cfg.opinion.resets.length+cfg.intel.entries.length+cfg.casus.entries.length+cfg.factions.entries.length+cfg.willpower.entries.length+cfg.utopia.entries.length+cfg.paragons.entries.length+cfg.megacorp.entries.length+1+cfg.federations.entries.length+cfg.nomads.entries.length+1+cfg.design.entries.length+1,ai_refit_period_days:2880,ai_refit_peace_only:true,ai_refit_shipyard_jobs:false,ai_rights_fixed:true,ai_leader_effective_level:3,ai_leader_progression:false,annual_fleet_bill:true,fleet_bill_period_days:360,ship_change_invalidation:false,mega_type_sites:1,design_period_days:1800,design_player_period_days:360,design_sites:4,nomads_period_days:1800,nomads_player_period_days:360,nomads_sites:5,federations_period_days:1800,federations_player_period_days:360,federations_sites:4,megacorp_period_days:1800,megacorp_player_period_days:360,megacorp_sites:7,paragons_period_days:360,paragons_sites:9,utopia_period_days:1800,utopia_player_period_days:360,utopia_sites:7,willpower_period_days:360,willpower_dlc_bit:35,faction_period_days:360,casus_period_days:1800,casus_player_period_days:360,casus_pair_index:true,casus_forced_deferred:true,
    telemetry:false,grouped_visibility:true,visibility_double_buffer:true,visibility_bound_fleets:32768,persistent_object_cache:true,diplomatic_weight_period_days:360,diplomatic_weight_player_days:90,phase_by_country:true,ui_subtotal_reused:true,
    opinion_period_days:cfg.opinion.interval_days,opinion_capacity:cfg.opinion.capacity,
    opinion_bytes:cfg.opinion.capacity*56,lifecycle_resets:cfg.opinion.resets.map(x=>x.name),
    native_opinion_cache:true,dedicated_worker:false,knowledge_period_days:cfg.intel.period_days,
    infiltration_period_days:cfg.intel.period_days,annual_numeric_snapshots:true,accumulated_days:true,
    intelligence_state_bytes:cfg.intel.state_bytes};}};
