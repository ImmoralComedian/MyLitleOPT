function filelistCheck(at, expected) {
    const actual = new Uint8Array(at.readByteArray(expected.length));
    if (expected.some((value, i) => value !== actual[i])) throw Error('File-list guard '+at);
}
const filelistBase = Process.getModuleByName('stellaris.exe').base;
for (const guard of cfg.guards) filelistCheck(filelistBase.add(guard.rva), guard.bytes);
const filelistModule = Module.load(cfg.native.path);
const filelistBindings = Memory.alloc(Process.pointerSize * 3);
filelistBindings.writePointer(filelistBase.add(cfg.enumerate));
filelistBindings.add(Process.pointerSize).writePointer(filelistBase.add(cfg.allocator));
filelistBindings.add(Process.pointerSize * 2).writePointer(ptr(0));
if (new NativeFunction(filelistModule.getExportByName('configure'), 'uint', ['pointer'])(filelistBindings) !== 1)
    throw Error('File-list bindings');
const filelistEntry = filelistBase.add(cfg.entry);
const filelistReplacement = filelistModule.getExportByName('enumerate_files');
const filelistOriginal = Interceptor.replaceFast(filelistEntry, filelistReplacement);
Interceptor.flush();
rpc.exports = {ready() {return {installed:true,telemetry:false,sites:1,
    entry:filelistEntry.toString(),replacement:filelistReplacement.toString(),original:filelistOriginal.toString()};}};
