// Direct native CALL; no interceptor, per-frame JavaScript, polling or counters.
const fleetIconsBase=Process.getModuleByName('stellaris.exe').base;
function fleetIconsCheck(at,expected){
    const actual=new Uint8Array(at.readByteArray(expected.length));
    if(expected.some((v,i)=>v!==actual[i]))throw Error('Fleet icon guard '+at);
}
for(const g of cfg.guards)fleetIconsCheck(fleetIconsBase.add(g.rva),g.bytes);
for(const s of cfg.sites)fleetIconsCheck(fleetIconsBase.add(s.rva),s.before);
const fleetIconsModule=Module.load(cfg.native.path);
const fleetIconsPage=Memory.alloc(Process.pageSize,{near:fleetIconsBase.add(cfg.sites[0].rva),maxDistance:0x3fff0000});
fleetIconsPage.writeByteArray([0xff,0x25,0,0,0,0]);
fleetIconsPage.add(6).writePointer(fleetIconsModule.getExportByName('contains'));
if(!Memory.protect(fleetIconsPage,Process.pageSize,'r-x'))throw Error('Fleet icon code protection');
function fleetIconsRelative(code,opcode,target,site){
    const from=fleetIconsBase.add(site+code.length+opcode.length+4);
    const delta=target.sub(from).toInt32();
    if(!from.add(delta).equals(target))throw Error('Fleet icon branch out of range');
    code.push(...opcode,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255);
}
const fleetIconsChanges=cfg.sites.map(s=>{
    // RCX=current list, EDX=signed count, R8D=desired full ID. The enclosing
    // function already owns aligned shadow space; all volatile regs are dead
    // at both continuations. The native ABI preserves live nonvolatile regs.
    const after=[0x49,0x8b,0x4d,0x58,0x41,0x8b,0x55,0x64,
        0x48,0x8b,0x44,0x24,0x68,0x46,0x8b,0x04,0xb8];
    // <=16 icons: scan inline without the native call or hint-table overhead.
    // Reverse order is equivalent for pure membership: neither result index nor
    // pointer is consumed. Unsigned JA routes negative counts to native's guard.
    after.push(0x83,0xfa,0x10,0x77,0x16,   // cmp edx,16; ja native
        0xff,0xca,0x78,0x22,              // dec edx; js absent
        0x48,0x8b,0x04,0xd1,              // mov rax,[rcx+rdx*8]
        0x44,0x39,0x80,0x38,0x04,0,0,     // cmp [rax+438],r8d
        0x75,0xef);                        // jne inline loop
    fleetIconsRelative(after,[0xe9],fleetIconsBase.add(s.found),s.rva);
    if(after.length!==44)throw Error('Fleet icon inline offsets');
    fleetIconsRelative(after,[0xe8],fleetIconsPage,s.rva);
    after.push(0x84,0xc0);
    fleetIconsRelative(after,[0x0f,0x85],fleetIconsBase.add(s.found),s.rva);
    if(after.length>s.before.length)throw Error('Fleet icon patch length');
    while(after.length<s.before.length)after.push(0x90);
    return {...s,after};
});
const fleetIconsApplied=[];
try{
    for(const s of fleetIconsChanges){
        fleetIconsApplied.push(s);
        Memory.patchCode(fleetIconsBase.add(s.rva),s.after.length,p=>p.writeByteArray(s.after));
        fleetIconsCheck(fleetIconsBase.add(s.rva),s.after);
    }
}catch(error){
    for(const s of fleetIconsApplied.reverse())Memory.patchCode(fleetIconsBase.add(s.rva),s.before.length,p=>p.writeByteArray(s.before));
    throw error;
}
rpc.exports={ready(){return {installed:true,sites:1,telemetry:false,persistent_object_cache:false,
    validated_index_hint_bytes:16384,scope:'Fleet map icon membership only',simulation_changed:false};}};
