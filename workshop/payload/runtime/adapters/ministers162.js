// Loaded only during the owned startup gate. Keep the first engine deadline.
// The common loop itself resets its per-controller countdown after every visit.
function verifyMinisters162(base,changed) {
    if (Process.arch!=='x64' || Process.pointerSize!==8 || cfg.world!==0x3359b98 ||
        cfg.site!==0x1cc1476 || cfg.days!==180 || cfg.guards.length!==14 || cfg.tables.length!==3)
        throw Error('Unsupported AI minister contract');
    const world=base.add(cfg.world).readPointer();
    if (!world.isNull() && world.add(0xa0).readU8()===1) throw Error('Simulation already active');
    let owners=0;
    for (const guard of cfg.guards) {
        const src=guard.bytes, offset=cfg.site-guard.rva;
        if (offset>=0 && offset<src.length) {
            if (guard.rva!==0x1cc10f0 || src.length!==1105 || src[offset]!==7 ||
                src[offset+1]!==0 || src[offset+2]!==0 || src[offset+3]!==0)
                throw Error('Unknown minister reset');
            owners++;
        }
        const data=new Uint8Array(base.add(guard.rva).readByteArray(src.length));
        if (data.length!==src.length || src.some((b,i)=>data[i]!==((changed && i===offset)?cfg.days:b)))
            throw Error('AI minister function changed');
    }
    if (owners!==1) throw Error('Missing minister reset owner');
    for (const t of cfg.tables) {
        if (t.targets.length!==5) throw Error('Missing AI dispatch slot');
        for (let k=0;k<5;k++)
            if (!base.add(t.rva+k*8).readPointer().equals(base.add(t.targets[k])))
                throw Error('AI dispatch table changed');
    }
}
function installMinisters162(base) {
    verifyMinisters162(base,false);
    // The remaining three bytes of the 32-bit immediate are zero.
    // On any error the launcher drops the complete gated child before retry.
    Memory.patchCode(base.add(cfg.site),1,p=>p.writeByteArray([cfg.days]));
    verifyMinisters162(base,true);
    return {installed:true,telemetry:false,sites:1,minister_days:cfg.days};
}
const ministers162Result=installMinisters162(Process.getModuleByName('stellaris.exe').base);
rpc.exports={ready(){return ministers162Result;}};
