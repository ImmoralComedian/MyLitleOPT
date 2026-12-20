const ui72Keep = [];
function ui72Check(base) {
    for (const guard of cfg.guards) {
        if (!guard.bytes.length) throw Error('UI72 empty guard');
        const bytes = new Uint8Array(base.add(guard.rva).readByteArray(guard.bytes.length));
        if (guard.bytes.some((value,i) => value !== bytes[i])) throw Error('UI72 guard '+guard.rva.toString(16));
    }
    for (const table of cfg.tables)
        if (!base.add(table.rva).readPointer().equals(base.add(table.target))) throw Error('UI72 method table');
}
function ui72Export(module,name) {
    const address = module.getExportByName(name);
    if (Process.findRangeByAddress(address)?.protection !== 'r-x') throw Error('UI72 export must be RX');
    return address;
}
function ui72Bind(base,module) {
    const settings = Memory.alloc(24);
    settings.writeU32(1); settings.add(4).writeU32(24);
    settings.add(8).writePointer(base); settings.add(16).writePointer(base.add(cfg.original));
    const bind = new NativeFunction(ui72Export(module,'bind'),'int',['pointer']);
    if (bind(settings) !== 1) throw Error('UI72 bind failed');
    ui72Keep.push(settings);
}
function ui72Relay(target,replacement) {
    const relay = Memory.alloc(Process.pageSize,{near:target,maxDistance:0x7ffff000});
    relay.writeByteArray([0x45,0x89,0xe1,0x48,0xb8]);
    relay.add(5).writePointer(replacement); relay.add(13).writeByteArray([0xff,0xe0]);
    if (!Memory.protect(relay,Process.pageSize,'r-x')) throw Error('UI72 relay protection');
    const displacement = Number(relay.toString())-Number(target.toString())-5;
    if (displacement < -2147483648 || displacement > 2147483647) throw Error('UI72 relay out of range');
    const data = new Uint8Array(5); data[0] = 0xe8;
    new DataView(data.buffer).setInt32(1,displacement,true);
    ui72Keep.push(relay);
    return data;
}
function ui72Write(target,bytes) {
    Memory.patchCode(target,5,buffer => buffer.writeByteArray(bytes));
    const current = new Uint8Array(target.readByteArray(5));
    if (bytes.some((value,i) => value !== current[i])) throw Error('UI72 patch readback');
}
function ui72Apply(target,bytes) {
    try { ui72Write(target,bytes); }
    catch (error) {
        try { ui72Write(target,cfg.call_bytes); }
        catch (rollback) { throw Error(String(error)+'; rollback: '+String(rollback)); }
        throw error;
    }
}
function ui72Install(base) {
    ui72Check(base);
    const module = Module.load(cfg.native.path);
    const replacement = ui72Export(module,'reuse');
    ui72Bind(base,module);
    const target = base.add(cfg.call);
    ui72Apply(target,ui72Relay(target,replacement));
    return {installed:true,sites:1,call:target.toString(),telemetry:false,frame_cache:false,
        fps_changed:false,dedicated_worker:false,unknown_rules:'original',false_result:'original'};
}
const ui72State = ui72Install(Process.getModuleByName('stellaris.exe').base);
rpc.exports = {ready() { return ui72State; }};
