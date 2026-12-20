// Native adapters only: no hot JS bridge, status cache, polling or counters.
const shroudBase=Process.getModuleByName('stellaris.exe').base;
function shroudCheck(at,expected){
    const actual=new Uint8Array(at.readByteArray(expected.length));
    if(expected.some((v,i)=>v!==actual[i]))throw Error('Shroud UI guard '+at);
}
for(const g of cfg.guards)shroudCheck(shroudBase.add(g.rva),g.bytes);
for(const s of cfg.sites)shroudCheck(shroudBase.add(s.rva),s.before);
const shroudModule=Module.load(cfg.native.path);
const shroudBindings=Memory.alloc(56);
shroudBindings.writeU32(1);shroudBindings.add(4).writeU32(56);
cfg.bindings.forEach((rva,i)=>shroudBindings.add(8+i*8).writePointer(shroudBase.add(rva)));
if(new NativeFunction(shroudModule.getExportByName('configure'),'uint',['pointer'])(shroudBindings)!==1)
    throw Error('Shroud UI bindings rejected');
const shroudPage=Memory.alloc(Process.pageSize,{near:shroudBase.add(cfg.sites[0].rva),maxDistance:0x3fff0000});
const shroudExports=['quadrant','neutral','icon'];
for(const [i,name] of shroudExports.entries()){
    const stub=shroudPage.add(i*32);
    stub.writeByteArray([0xff,0x25,0,0,0,0]);stub.add(6).writePointer(shroudModule.getExportByName(name));
}
if(!Memory.protect(shroudPage,Process.pageSize,'r-x'))throw Error('Shroud UI code protection');
const shroudChanges=cfg.sites.map(s=>{
    const target=shroudPage.add(shroudExports.indexOf(s.export)*32),from=shroudBase.add(s.rva+5);
    const delta=target.sub(from).toInt32();
    if(!from.add(delta).equals(target))throw Error('Shroud UI thunk out of range');
    return {...s,after:[0xe8,delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255]};
});
const shroudApplied=[];
try{
    for(const s of shroudChanges){
        shroudApplied.push(s);
        Memory.patchCode(shroudBase.add(s.rva),5,p=>p.writeByteArray(s.after));
        shroudCheck(shroudBase.add(s.rva),s.after);
    }
}catch(error){
    for(const s of shroudApplied.reverse())Memory.patchCode(shroudBase.add(s.rva),5,p=>p.writeByteArray(s.before));
    throw error;
}
rpc.exports={ready(){return {installed:true,sites:6,telemetry:false,persistent_object_cache:false,
    scope:'Shroud UI sprite names only',simulation_changed:false};}};
