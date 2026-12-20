function ui69Check(base) {
    for (const guard of cfg.guards) {
        if (guard.bytes.length === 0) throw Error('UI69 empty guard');
        const bytes = new Uint8Array(base.add(guard.rva).readByteArray(guard.bytes.length));
        if (guard.bytes.some((value, i) => value !== bytes[i]))
            throw Error('UI69 guard ' + guard.rva.toString(16));
    }
}
function ui69Executable(address) {
    if (Process.findRangeByAddress(address)?.protection !== 'r-x')
        throw Error('UI69 export must be RX');
}
function ui69Install(base) {
    ui69Check(base);
    // These mutable engine globals live in zero-filled PE data, not file bytes.
    for (const [rva, size] of [[cfg.matrix,64],[cfg.point,12],[cfg.counter,4]]) {
        const address = base.add(rva);
        const range = Process.findRangeByAddress(address);
        if (!range || range.protection !== 'rw-' ||
            address.add(size).compare(range.base.add(range.size)) > 0)
            throw Error('UI69 engine data range');
    }
    const module = Module.load(cfg.native.path);
    const configure = module.getExportByName('configure');
    const replacement = module.getExportByName('walk');
    ui69Executable(configure);
    ui69Executable(replacement);
    const binding = Memory.alloc(40);
    binding.writeU32(1);
    binding.add(4).writeU32(40);
    for (const [i, rva] of [cfg.append, cfg.matrix, cfg.point, cfg.counter].entries())
        binding.add(8 + i * 8).writePointer(base.add(rva));
    if (new NativeFunction(configure, 'uint', ['pointer'])(binding) !== 1)
        throw Error('UI69 bindings rejected');
    const leaves=Memory.alloc(56);
    leaves.writeU32(1);leaves.add(4).writeU32(56);
    cfg.leaves.forEach((rva,i)=>leaves.add(8+i*8).writePointer(base.add(rva)));
    const configureLeaves=module.getExportByName('tree_configure94');ui69Executable(configureLeaves);
    if(new NativeFunction(configureLeaves,'uint',['pointer'])(leaves)!==1)
        throw Error('UI94 tree bindings rejected');
    const entry = base.add(cfg.entry);
    let original;
    try {
        original = Interceptor.replaceFast(entry, replacement);
        Interceptor.flush();
    } catch (error) {
        try { Interceptor.revert(entry); Interceptor.flush(); }
        catch (rollback) { throw Error(String(error) + '; rollback: ' + String(rollback)); }
        throw error;
    }
    return {installed: true, telemetry: false, sites: 1, entry: entry.toString(),
        replacement: replacement.toString(), original: original.toString(),
        dedicated_worker: false, fps_changed: false, frame_cache: false};
}
const ui69State = ui69Install(Process.getModuleByName('stellaris.exe').base);
rpc.exports = {ready() { return ui69State; }};
