// Startup-only, transactional patching. No per-frame JavaScript callbacks.
const map77Keep=[];
function map77Check(base){
    if(!base.add(0x384a800).readPointer().isNull())throw Error('Map77 requires gated startup');
    for(const g of cfg.guards){
        if(!g.bytes.length)throw Error('Map77 empty guard');
        const actual=new Uint8Array(base.add(g.rva).readByteArray(g.bytes.length));
        if(g.bytes.some((v,i)=>v!==actual[i]))throw Error('Map77 guard '+g.rva.toString(16));
    }
    for(const g of cfg.pointers)
        if(!base.add(g.rva).readPointer().equals(base.add(g.target)))throw Error('Map77 vtable guard');
}
function map77Export(module,name){
    const at=module.getExportByName(name);
    if(Process.findRangeByAddress(at)?.protection!=='r-x')throw Error('Map77 export must be RX');
    return at;
}
function map77Pointer(address){
    let value=BigInt(address.toString()),bytes=[];
    for(let i=0;i<8;i++){bytes.push(Number(value&255n));value>>=8n;}
    return bytes;
}
function map77Rel32(value){
    if(value< -2147483648||value>2147483647)throw Error('Map77 relay out of range');
    return [value&255,(value>>>8)&255,(value>>>16)&255,(value>>>24)&255];
}
function map77Write(at,bytes){
    Memory.patchCode(at,bytes.length,p=>p.writeByteArray(bytes));
    const actual=new Uint8Array(at.readByteArray(bytes.length));
    if(bytes.some((v,i)=>v!==actual[i]))throw Error('Map77 write verification');
}
function map77Relay(base,available,system){
    const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.sites[0].rva),maxDistance:0x3fff0000});
    const jump=[0xff,0x25,0,0,0,0];
    const bytes=[0x48,0xb8,...map77Pointer(base.add(0x2534830)),
        0x48,0x39,0x81,0xa8,1,0,0,0x75,0x0e,...jump,...map77Pointer(available),
        ...jump,...map77Pointer(base.add(0x9b8190))];
    page.writeByteArray(bytes);
    page.add(64).writeByteArray([...jump,...map77Pointer(system)]);
    if(!Memory.protect(page,Process.pageSize,'r-x'))throw Error('Map77 relay protection');
    map77Keep.push(page);return page;
}
function map77Bytes(base,entry,group,relay,module){
    if(entry.name==='survey_system'){
        const end=base.add(entry.rva+entry.prefix.length+4);
        const delta=Number(BigInt(relay.add(entry.relay_offset).toString())-BigInt(end.toString()));
        return [...entry.prefix,...map77Rel32(delta),...entry.suffix];
    }
    if(entry.name==='survey_lookup')
        return [...entry.prefix,...map77Pointer(map77Export(module,entry.name)),...entry.suffix];
    if(entry.name==='resource_available')
        return [0xe8,...map77Rel32(Number(BigInt(relay.toString())-BigInt(base.add(entry.rva+5).toString())))];
    const bytes=[0x48,0x89,0xf9,0x4c,0x89,0xfa,0x48,0xb8,...map77Pointer(group),
        0xff,0xd0,0x48,0x89,0xc6];
    bytes.push(0xe9,...map77Rel32(entry.end-entry.rva-bytes.length-5));
    while(bytes.length<entry.end-entry.rva)bytes.push(0x90);
    if(bytes.length!==entry.end-entry.rva)throw Error('Map77 block size');
    return bytes;
}
function map77Install(base){
    map77Check(base);
    const module=Module.load(cfg.native.path),group=map77Export(module,'update_group'),
        available=map77Export(module,'resource_available');
    const configure=new NativeFunction(map77Export(module,'configure'),'uint',['pointer']);
    const bindings=Memory.alloc(16);bindings.writeU32(1);bindings.add(4).writeU32(16);bindings.add(8).writePointer(base);
    if(configure(bindings)!==1)throw Error('Map77 configure failed');
    const relay=map77Relay(base,available,map77Export(module,'survey_system')),attempted=[];
    const entries=cfg.sites.map(e=>({at:base.add(e.rva),name:e.name,
        before:Array.from(new Uint8Array(base.add(e.rva).readByteArray(e.end-e.rva))),
        after:map77Bytes(base,e,group,relay,module)}));
    try{
        for(const e of entries){attempted.push(e);map77Write(e.at,e.after);}
    }catch(error){
        const failures=[];
        for(const e of attempted.reverse())try{map77Write(e.at,e.before);}catch(failure){failures.push(String(failure));}
        if(failures.length)throw Error(String(error)+'; rollback: '+failures.join('; '));
        throw error;
    }
    return {installed:true,sites:entries.length,functions:entries.map(e=>({name:e.name,target:e.at.toString(),bytes:e.after})),
        relay:relay.toString(),telemetry:false,frame_cache:false,fps_changed:false,dedicated_worker:false};
}
const map77State=map77Install(Process.getModuleByName('stellaris.exe').base);
rpc.exports={ready(){return map77State;}};
