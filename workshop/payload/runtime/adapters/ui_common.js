// Startup only: no UI callbacks through JavaScript, timers or instrumentation.
const uiBase=Process.getModuleByName('stellaris.exe').base;
function uiCheck(at,expected){
    if(!expected.length)throw Error('UI93 empty guard');
    const got=new Uint8Array(at.readByteArray(expected.length));
    const mismatch=expected.findIndex((v,i)=>v!==got[i]);
    if(mismatch!==-1)throw Error('UI93 guard '+at+' offset='+mismatch+' expected='+expected[mismatch]+' got='+got[mismatch]);
}
const uiVisualKeep={attempted:[],originals:[],bindings:null};
if(!uiBase.add(cfg.visual.manager).readPointer().isNull())throw Error('UI93 install before worker creation');
const uiVisualWorld=uiBase.add(cfg.visual.world).readPointer();
    if(!uiVisualWorld.isNull()&&uiVisualWorld.add(0xa0).readU8()===1)throw Error('UI93 install before simulation');
for(const g of cfg.visual.compatible){
    const bytes=new Uint8Array(uiBase.add(g.rva).readByteArray(g.original.length));
    if(![g.original,g.patched].some(v=>v.every((b,i)=>b===bytes[i])))throw Error('UI93 incompatible prior draw patch');
}
for(const g of cfg.guards)uiCheck(uiBase.add(g.rva),g.bytes);
for(const s of cfg.sites)uiCheck(uiBase.add(s.rva),s.before);
for(const p of cfg.overlay120.pointers)if(!uiBase.add(p.rva).readPointer().equals(uiBase.add(p.target)))throw Error('Map120 vtable guard');
const uiModule=Module.load(cfg.native.path),uiBindings=Memory.alloc(48);
 if(!Number.isInteger(cfg.mask169)||cfg.mask169<0||cfg.mask169>=4||
    new NativeFunction(uiModule.getExportByName('choices169'),'uint',['uint'])(cfg.mask169)!==1)
    throw Error('Invalid startup policy');
uiBindings.writeU32(1);uiBindings.add(4).writeU32(48);
cfg.bindings.forEach((rva,i)=>uiBindings.add(8+i*8).writePointer(uiBase.add(rva)));
if(new NativeFunction(uiModule.getExportByName('configure'),'uint',['pointer'])(uiBindings)!==1)
    throw Error('UI66 configure rejected');
const uiInput94=Memory.alloc(32);
uiInput94.writeU32(1);uiInput94.add(4).writeU32(32);
cfg.input_leaves.forEach((rva,i)=>uiInput94.add(8+i*8).writePointer(uiBase.add(rva)));
if(new NativeFunction(uiModule.getExportByName('input_configure94'),'uint',['pointer'])(uiInput94)!==1)
    throw Error('UI94 input bindings rejected');
const uiInput135=Memory.alloc(48);
uiInput135.writeU32(1);uiInput135.add(4).writeU32(48);
uiInput135.add(8).writeU32(cfg.input135.hz);uiInput135.add(12).writeU32(cfg.input135.mode);
uiInput135.add(16).writePointer(Module.getGlobalExportByName('GetKeyboardState'));
uiInput135.add(24).writePointer(Module.getGlobalExportByName('GetCursorPos'));
uiInput135.add(32).writePointer(uiBase.add(cfg.input135.gui));
uiInput135.add(40).writePointer(uiBase.add(cfg.input135.mouse_vtable));
if(new NativeFunction(uiModule.getExportByName('input_configure135'),'uint',['pointer'])(uiInput135)!==1)
    throw Error('UI135 input configure rejected');
const uiPage=Memory.alloc(Process.pageSize,{near:uiBase.add(cfg.sites[2].rva),maxDistance:0x3fff0000});
uiPage.writeByteArray([0xff,0x25,0,0,0,0]);uiPage.add(6).writePointer(uiModule.getExportByName('input_handlers'));
uiPage.add(32).writeByteArray([0xff,0x25,0,0,0,0]);
uiPage.add(38).writePointer(uiModule.getExportByName('visual_map'));
const overlayBindings120=Memory.alloc(64);
cfg.overlay120.bindings.forEach((r,i)=>overlayBindings120.add(i*8).writePointer(uiBase.add(r)));
if(new NativeFunction(uiModule.getExportByName('overlay_configure120'),'uint',['pointer','uint'])(overlayBindings120,8)!==1)throw Error('Map120 bindings');
for(const s of cfg.sites.filter(s=>s.kind==='overlay120')){
 const p=uiPage.add(s.relay_offset);p.writeByteArray([0xff,0x25,0,0,0,0]);p.add(6).writePointer(uiModule.getExportByName(s.export));
}
if(!Memory.protect(uiPage,Process.pageSize,'r-x'))throw Error('UI66 code protection');
function uiRelative(code,opcode,target,rva){
    const from=uiBase.add(rva+code.length+5),delta=target.sub(from).toInt32();
    if(!from.add(delta).equals(target))throw Error('UI66 branch range');
    code.push(opcode,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255);
}
const uiChanges=cfg.sites.filter(s=>!(s.kind==='entry'&&cfg.omit169.includes(91))&&
            !(s.kind==='overlay120'&&(cfg.mask169&1))).map(s=>{
    let after;
    if(s.kind==='entry'){
        const scratch=Memory.alloc(14);scratch.writeByteArray([0xff,0x25,0,0,0,0]);
        scratch.add(6).writePointer(uiModule.getExportByName(s.export));
        after=Array.from(new Uint8Array(scratch.readByteArray(14)));
    }else if(s.kind==='overlay120'){
        after=[];uiRelative(after,0xe8,uiPage.add(s.relay_offset),s.rva);
    }else if(s.kind==='visual_map'){
        after=[];uiRelative(after,0xe8,uiPage.add(32),s.rva);
    }else{
        // Existing caller owns shadow space. RSI=manager,RBP+68=device,R12=selected.
        // All changed volatile registers and flags are dead at the continuation.
        after=[0x48,0x89,0xf1,0x48,0x8b,0x55,0x68,0x4d,0x89,0xe0];
        uiRelative(after,0xe8,uiPage,s.rva);uiRelative(after,0xe9,uiBase.add(cfg.continuation),s.rva);
        while(after.length<s.before.length)after.push(0x90);
    }
    if(after.length!==s.before.length)throw Error('UI66 patch length');
    return {...s,after};
});
const uiApplied=[];
try{
    for(const s of uiChanges){
        uiApplied.push(s);Memory.patchCode(uiBase.add(s.rva),s.after.length,p=>p.writeByteArray(s.after));
        uiCheck(uiBase.add(s.rva),s.after);
    }
    for(const s of cfg.visual.entries){
        const target=uiModule.getExportByName(s.export);
        if(Process.findRangeByAddress(target)?.protection!=='r-x')throw Error('UI93 export must be RX');
        uiVisualKeep.attempted.push(s.rva);
        uiVisualKeep.originals.push(Interceptor.replaceFast(uiBase.add(s.rva),target));
    }
    const k=Process.getModuleByName('kernel32.dll');
    const freq=Memory.alloc(8);
    if(new NativeFunction(k.getExportByName('QueryPerformanceFrequency'),'int',['pointer'])(freq)!==1)
        throw Error('UI93 frequency unavailable');
    const b=Memory.alloc(104);uiVisualKeep.bindings=b;
    b.writeU32(1);b.add(4).writeU32(104);
    const values=[...cfg.visual.globals.map(r=>uiBase.add(r)),k.getExportByName('QueryPerformanceCounter'),
        k.getExportByName('GetCurrentThreadId'),...uiVisualKeep.originals,uiBase.add(cfg.visual.render),uiBase.add(cfg.visual.map)];
    values.forEach((p,i)=>b.add(8+i*8).writePointer(p));
    b.add(80).writeU64(freq.readU64());b.add(88).writeU32(cfg.visual.hz);b.add(92).writeU32(cfg.visual.map_enabled);
    b.add(96).writePointer(uiBase.add(cfg.visual.due));
    if(new NativeFunction(uiModule.getExportByName('visual_configure'),'uint',['pointer'])(b)!==1)
        throw Error('UI93 configure rejected');
    Interceptor.flush();
}catch(error){
    const failures=[];
    for(const rva of uiVisualKeep.attempted.slice().reverse()){
        try{Interceptor.revert(uiBase.add(rva));}catch(e){failures.push(String(e));}
    }
    for(const s of uiApplied.slice().reverse()){
        try{Memory.patchCode(uiBase.add(s.rva),s.before.length,p=>p.writeByteArray(s.before));uiCheck(uiBase.add(s.rva),s.before);}
        catch(e){failures.push(String(e));}
    }
    try{Interceptor.flush();}catch(e){failures.push(String(e));}
    if(failures.length)throw Error(String(error)+'; rollback: '+failures.join('; '));
    throw error;
}
rpc.exports={ready(){return {installed:true,sites:cfg.sites.length+cfg.visual.entries.length,telemetry:false,persistent_object_cache:false,
    input_cadence_unchanged:cfg.input135.mode!==1,input135_hz:cfg.input135.hz,input135_mode:cfg.input135.mode,platform_service_unchanged:true,device_service_unchanged:true,
    visual_update_hz:cfg.visual.hz,only_fastest_unpaused:true,input_forces_refresh:true,native_service_interval_preserved:true,
    native_front_buffer_reused:false,map_updates_limited:cfg.visual.map_enabled===1,fps_changed:false,full_native_render:true,experiment:'map_overlay120',bulk_fleet_resource_rows_hidden:true,resource_preparation_skipped:true,hovered_system_retained:true,input_grace_ms:2000,dedicated_worker:false};}};

rpc.exports.inputmode135=function(mode,hz){
 return new NativeFunction(uiModule.getExportByName('input_mode135'),'uint',['uint','uint'])(mode,hz)===1;
};
