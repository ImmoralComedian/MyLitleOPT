// Startup-only guarded patch. No callbacks, timers, counters or worker threads.
const base59 = Process.getModuleByName('stellaris.exe').base;
function check59(address, bytes) {
    const actual = new Uint8Array(address.readByteArray(bytes.length));
    if (bytes.some((b, i) => b !== actual[i])) throw Error('Vivarium59 guard '+address);
}
for (const site of cfg.sites) check59(base59.add(site.rva), site.before);
const applied59 = [];
try {
    for (const site of cfg.sites) {
        const address = base59.add(site.rva);
        applied59.push(site);
        Memory.patchCode(address, site.after.length, p => p.writeByteArray(site.after));
        check59(address, site.after);
    }
} catch (error) {
    for (const site of applied59.reverse())
        Memory.patchCode(base59.add(site.rva), site.before.length, p => p.writeByteArray(site.before));
    throw error;
}
rpc.exports = {ready() {return {installed:true, telemetry:false, sites:cfg.sites.length,
    scope:'vivarium UI only', tank_3d:false, detail_3d:false, simulation_changed:false};}};
