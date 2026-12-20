"""Keep the executable's CRT initialization lock valid until process teardown.

The host retains its instrumentation session until the owned game exits. A late
thread can therefore run the executable's TLS initializer after CRT atexit.
Only this exact-build, process-final cleanup routine is deferred. Windows closes
its optional event and frees the critical section with the exiting process.
There is no exception suppression, new thread, polling, or DLL unloading here.
"""
import json

RVA = 0x21ed210
EXPECTED = bytes.fromhex('4883ec28488d0d751d1601ff152f022100488b0d601d16014885c97406ff159d0121004883c428c3')

def source():
    return 'const lifetimeCfg='+json.dumps(dict(rva=RVA, before=list(EXPECTED)))+';\n'+BODY

BODY = r'''
if (Process.arch !== 'x64') throw Error('CRT lifetime requires x64');
const lifetimeBase = Process.getModuleByName('stellaris.exe').base;
const lifetimeAt = lifetimeBase.add(lifetimeCfg.rva);
function lifetimeCheck(expected) {
 const bytes = new Uint8Array(lifetimeAt.readByteArray(expected.length));
 if (expected.some((x,i)=>bytes[i]!==x)) throw Error('CRT lifetime byte guard');
}
const lifetimeWorld = lifetimeBase.add(0x3359b98).readPointer();
if (!lifetimeWorld.isNull() && lifetimeWorld.add(0xa0).readU8()===1)
 throw Error('Install CRT lifetime before simulation');
lifetimeCheck(lifetimeCfg.before);
try {
 Memory.patchCode(lifetimeAt,1,p=>p.writeByteArray([0xc3]));
 lifetimeCheck([0xc3,...lifetimeCfg.before.slice(1)]);
} catch (error) {
 Memory.patchCode(lifetimeAt,1,p=>p.writeByteArray([lifetimeCfg.before[0]]));
 lifetimeCheck(lifetimeCfg.before);
 throw error;
}
rpc.exports = {ready(){return {installed:true,cleanup_rva:lifetimeCfg.rva,
 resource_release:'process_teardown',exception_handler:false,extra_threads:0};}};
'''
