// One startup-only data-reference change. No hooks, polling, or UI callbacks.
const markerSite=Process.getModuleByName(cfg.module).base.add(cfg.rva);
function markerCheck(expected){
    const actual=new Uint8Array(markerSite.readByteArray(expected.length));
    if(expected.some((b,i)=>b!==actual[i]))throw Error('Version marker instruction guard');
}
markerCheck(cfg.before);
const markerText=Memory.alloc(Process.pageSize,{near:markerSite,maxDistance:0x3fff0000});
markerText.writeUtf8String(cfg.suffix);
if(!Memory.protect(markerText,Process.pageSize,'r--'))throw Error('Version marker data protection');
const markerNext=markerSite.add(7),markerDelta=markerText.sub(markerNext).toInt32();
if(!markerNext.add(markerDelta).equals(markerText))throw Error('Version marker address range');
const markerAfter=[0x4c,0x8d,0x05,markerDelta&255,(markerDelta>>>8)&255,
                   (markerDelta>>>16)&255,(markerDelta>>>24)&255];
try{
    Memory.patchCode(markerSite,7,p=>p.writeByteArray(markerAfter));
    markerCheck(markerAfter);
}catch(error){
    Memory.patchCode(markerSite,7,p=>p.writeByteArray(cfg.before));
    throw error;
}
rpc.exports={ready(){return {installed:true,label:cfg.label,telemetry:false};}};
