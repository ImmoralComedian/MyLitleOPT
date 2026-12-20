// Startup-only direct native calls: no per-call JS bridge or retained result cache.
const archiveBase = Process.getModuleByName('stellaris.exe').base;
function archiveCheck(at, expected) {
    const actual = new Uint8Array(at.readByteArray(expected.length));
    if (expected.some((b,i) => b !== actual[i])) throw Error('Archive UI guard '+at);
}
for (const g of cfg.guards) archiveCheck(archiveBase.add(g.rva), g.bytes);
for (const s of cfg.sites) archiveCheck(archiveBase.add(s.rva), s.before);
const archiveModule = Module.load(cfg.native.path);
const archiveBindings = Memory.alloc(56);
archiveBindings.writeU32(1); archiveBindings.add(4).writeU32(56);
cfg.bindings.forEach((rva,i) => archiveBindings.add(8+i*8).writePointer(archiveBase.add(rva)));
if (new NativeFunction(archiveModule.getExportByName('configure'),'uint',['pointer'])(archiveBindings)!==1)
    throw Error('Archive UI bindings rejected');
const archivePage = Memory.alloc(Process.pageSize,
    {near:archiveBase.add(cfg.sites[0].rva),maxDistance:0x3fff0000});
const archiveExports = ['count_category','collect_category'];
for (const [i,name] of archiveExports.entries()) {
    const stub = archivePage.add(i*32);
    stub.writeByteArray([0xff,0x25,0,0,0,0]);
    stub.add(6).writePointer(archiveModule.getExportByName(name));
}
if (!Memory.protect(archivePage,Process.pageSize,'r-x')) throw Error('Archive UI code protection');
const archiveChanges = cfg.sites.map(s => {
    const target = archivePage.add(archiveExports.indexOf(s.export)*32);
    const from = archiveBase.add(s.rva+5);
    const delta = target.sub(from).toInt32();
    if (!from.add(delta).equals(target)) throw Error('Archive UI thunk out of range');
    return {...s,after:[0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255]};
});
const archiveApplied = [];
try {
    for (const s of archiveChanges) {
        archiveApplied.push(s);
        Memory.patchCode(archiveBase.add(s.rva),5,p=>p.writeByteArray(s.after));
        archiveCheck(archiveBase.add(s.rva),s.after);
    }
} catch (error) {
    for (const s of archiveApplied.reverse())
        Memory.patchCode(archiveBase.add(s.rva),5,p=>p.writeByteArray(s.before));
    throw error;
}
rpc.exports = {ready() {return {installed:true,sites:3,telemetry:false,
    persistent_object_cache:false,scope:'archive UI only',simulation_changed:false};}};
