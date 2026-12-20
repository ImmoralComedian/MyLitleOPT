function popBytes(at,n){return Array.from(new Uint8Array(at.readByteArray(n)));}
function popCheck(at,bytes){if(popBytes(at,bytes.length).some((v,i)=>v!==bytes[i]))throw new Error('Population guard '+at);}
function popRel(from,to){
 const d=to.sub(from.add(4)).toInt32();
 if(!from.add(4).add(d).equals(to))throw new Error('Population displacement');
 return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
}
function popPrepare(base){
 const module=Module.load(cfg.native.path);
 const configure=new NativeFunction(module.getExportByName('configure'),'uint',['pointer']);
 if(configure(base)!==1)throw new Error('Population configuration');
 const page=Memory.alloc(Process.pageSize,{near:base.add(0x73c258),maxDistance:0x3fff0000});
 const code=[],emit=s=>code.push(...s.split(' ').map(v=>parseInt(v,16)));
 const address=(op,to)=>{emit(op);code.push(...popRel(page.add(code.length),to));};
 // Original game frame/shadow space stays in place. The DLL follows Windows ABI.
 emit('48 8b ce 48 8b d3 45 8b c5'); // RSI population, RBX staging, R13D day in the new native frame
 address('e8',page.add(0x100));emit('85 c0');
 address('0f 85',base.add(0x73c3c4));
 code.push(...cfg.sites[0].before);
 // Conditional transfer avoids Windows treating this live frame as an epilog.
 emit('31 c0');address('0f 84',base.add(0x73c260));emit('0f 0b');
 page.writeByteArray(code);page.add(0x300).writeByteArray(cfg.unwind);
 for(const [offset,name] of [[0x100,'reuse_population'],[0x120,'job_bonus']]){
  page.add(offset).writeByteArray([0xff,0x25,0,0,0,0]);page.add(offset+6).writePointer(module.getExportByName(name));
 }
 const table=Memory.alloc(12);[0,code.length,0x300].forEach((v,i)=>table.add(i*4).writeU32(v));
 Memory.protect(page,Process.pageSize,'r-x');
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'uint8',['pointer','uint','pointer']);
 if(!add(table,1,page))throw new Error('Population unwind registration');
 return {module,page,table,code};
}
function popInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install population before simulation');
 for(const g of cfg.guards)popCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)popCheck(base.add(s.site),s.before);
 const built=popPrepare(base),replacements=[];
 replacements.push([0xe9,...popRel(base.add(0x73c259),built.page),0x90,0x90,0x90]);
 // Keep the original power/rounding code. A+B is returned in the first output,
 // while RBX=0 makes the remaining original ADD sequence use that same sum.
 const weights=[0xe8,...popRel(base.add(0x91a93b),built.page.add(0x120)),0x31,0xdb];
 while(weights.length<26)weights.push(0x90);replacements.push(weights);
 replacements.push([0xb8,0xb7,0x60,0x0b,0xb6,0x41,0xf7,0xe1,0xc1,0xea,0x06,0x6b,0xc2,0x5a]);
 cfg.sites.forEach((s,i)=>{
  const at=base.add(s.site),bytes=replacements[i];
  Memory.patchCode(at,bytes.length,p=>p.writeByteArray(bytes));popCheck(at,bytes);
 });
 return {...built,replacements};
}
let populationKeep;
if(!cfg.fixture){
 if(Process.arch!=='x64')throw new Error('Population requires x64');
 populationKeep=popInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length,period_days:90};}};
}
