function map75Check(base) {
    for (const guard of cfg.guards) {
        if (guard.bytes.length === 0) throw Error('Map75 empty guard');
        const bytes = new Uint8Array(base.add(guard.rva).readByteArray(guard.bytes.length));
        if (guard.bytes.some((value, i) => value !== bytes[i]))
            throw Error('Map75 guard ' + guard.rva.toString(16));
    }
}
function map75Export(module, name) {
    const address = module.getExportByName(name);
    if (Process.findRangeByAddress(address)?.protection !== 'r-x')
        throw Error('Map75 export must be RX');
    return address;
}
function map75Configure(module, base) {
    const configure = new NativeFunction(map75Export(module, 'configure'), 'uint', ['pointer']);
    const bindings = Memory.alloc(24);
    bindings.writeU32(1);
    bindings.add(4).writeU32(24);
    bindings.add(8).writePointer(base.add(cfg.leaves.hide_leaf));
    bindings.add(16).writePointer(base.add(cfg.leaves.list_get));
    if (configure(bindings) !== 1) throw Error('Map75 configure failed');
}
function map75Rollback(attempted, error) {
    const failures = [];
    for (const target of attempted.reverse()) {
        try { Interceptor.revert(target); }
        catch (rollback) { failures.push(String(rollback)); }
    }
    try { Interceptor.flush(); }
    catch (rollback) { failures.push(String(rollback)); }
    if (failures.length) throw Error(String(error) + '; rollback: ' + failures.join('; '));
    throw error;
}
function map75Install(base) {
    map75Check(base);
    const module = Module.load(cfg.native.path);
    const targets = cfg.entries.map(entry => ({name:entry.name, target:base.add(entry.rva),
        replacement:map75Export(module, entry.name)}));
    map75Configure(module, base);
    const attempted = [], installed = [];
    try {
        for (const entry of targets) {
            attempted.push(entry.target);
            const original = Interceptor.replaceFast(entry.target, entry.replacement);
            installed.push({name:entry.name, target:entry.target.toString(),
                replacement:entry.replacement.toString(), original:original.toString()});
        }
        Interceptor.flush();
    } catch (error) { map75Rollback(attempted, error); }
    return {installed:true, sites:installed.length, functions:installed, telemetry:false,
        frame_cache:false, fps_changed:false, dedicated_worker:false};
}
const map75State = map75Install(Process.getModuleByName('stellaris.exe').base);
rpc.exports = {ready() { return map75State; }};
