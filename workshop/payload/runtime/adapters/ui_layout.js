function ui70Check(base) {
    for (const guard of cfg.guards) {
        if (guard.bytes.length === 0) throw Error('UI70 empty guard');
        const bytes = new Uint8Array(base.add(guard.rva).readByteArray(guard.bytes.length));
        if (guard.bytes.some((value,i) => value !== bytes[i]))
            throw Error('UI70 guard ' + guard.rva.toString(16));
    }
}
function ui70Executable(address) {
    if (Process.findRangeByAddress(address)?.protection !== 'r-x')
        throw Error('UI70 export must be RX');
}
function ui70Rollback(attempted, error) {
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
function ui70Install(base) {
    ui70Check(base);
    const module = Module.load(cfg.native.path);
    const targets = cfg.entries.map(entry => {
        const replacement = module.getExportByName(entry.name);
        ui70Executable(replacement);
        return {name:entry.name, target:base.add(entry.rva), replacement};
    });
    const attempted = [];
    const installed = [];
    try {
        for (const entry of targets) {
            attempted.push(entry.target);
            const original = Interceptor.replaceFast(entry.target,entry.replacement);
            installed.push({name:entry.name, target:entry.target.toString(),
                replacement:entry.replacement.toString(), original:original.toString()});
        }
        Interceptor.flush();
    } catch (error) { ui70Rollback(attempted,error); }
    return {installed:true,sites:installed.length,functions:installed,telemetry:false,
        frame_cache:false,fps_changed:false,dedicated_worker:false};
}
const ui70State = ui70Install(Process.getModuleByName('stellaris.exe').base);
rpc.exports = {ready() { return ui70State; }};
