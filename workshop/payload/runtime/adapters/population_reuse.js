function reuseBytes(at,n){return Array.from(new Uint8Array(at.readByteArray(n)));}
function reuseCheck(at,bytes){if(reuseBytes(at,bytes.length).some((v,i)=>v!==bytes[i]))throw Error('Reuse guard '+at);}
function reuseRel(from,to){const d=to.sub(from.add(4)).toInt32();if(!from.add(4).add(d).equals(to))throw Error('Reuse displacement');return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];}
function reuseHabitability(base){
 const start=base.add(cfg.habitability.site),code=[];
 const emit=s=>code.push(...s.split(' ').map(v=>parseInt(v,16)));
 emit('33 db 48 89 5c 24 48 48 89 5c 24 50 8b bf b0 04 00 00 8d 4b 08 e8');
 code.push(...reuseRel(start.add(code.length),base.add(0x21ecde4)));
 emit('48 89 44 24 48 89 38 c7 40 04 14 00 00 00 c7 44 24 50 02 00 00 00 c7 44 24 54 02 00 00 00 e9');
 code.push(...reuseRel(start.add(code.length),base.add(cfg.habitability.end)));
 while(code.length<cfg.habitability.before.length)code.push(0x90);
 Memory.patchCode(start,code.length,p=>p.writeByteArray(code));reuseCheck(start,code);return code;
}
function reuseInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install reuse before simulation');
 for(const g of cfg.guards)reuseCheck(base.add(g.rva),g.bytes);
 for(const s of cfg.sites)reuseCheck(base.add(s.site),s.before);
 reuseCheck(base.add(cfg.habitability.site),cfg.habitability.before);
 const module=Module.load(cfg.native.path);
 if(!Number.isInteger(cfg.mask169)||cfg.mask169<0||cfg.mask169>=2||
    new NativeFunction(module.getExportByName('choices169'),'uint',['uint'])(cfg.mask169)!==1)
    throw Error('Invalid startup policy');
 const configure=new NativeFunction(module.getExportByName('configure'),'uint',['pointer','pointer']);
 if(configure(base,Module.getGlobalExportByName('GetCurrentThreadId'))!==1)throw Error('Reuse configuration');
 const aggregateModule=Module.load(cfg.ai_economy.path);
 if(new NativeFunction(module.getExportByName('configure_ai_economy'),'uint',['pointer'])(aggregateModule.getExportByName('aggregate_group_economy_disabled'))!==1)throw Error('Aggregate economy binding');
 const page=Memory.alloc(Process.pageSize,{near:base.add(0xb18a90),maxDistance:0x3fff0000});
 const replacements=[];
 cfg.sites.forEach((s,i)=>{
  const relay=page.add(i*16);relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(module.getExportByName(s.export));
  replacements.push([s.before[0],...reuseRel(base.add(s.site+1),relay)]);
 });
 Memory.protect(page,Process.pageSize,'r-x');
 const written=[];let habitability;
 try {
  cfg.sites.forEach((s,i)=>{
   if(cfg.omit169.includes(27)&&!['group_production','group_upkeep'].includes(s.export))return;
   written.push({at:base.add(s.site),before:s.before});Memory.patchCode(base.add(s.site),5,p=>p.writeByteArray(replacements[i]));reuseCheck(base.add(s.site),replacements[i]);});
  if(!cfg.omit169.includes(27)){
  written.push({at:base.add(cfg.habitability.site),before:cfg.habitability.before});
  habitability=reuseHabitability(base);
  }
 } catch(error) {
  const failures=[];
  for(const item of written.reverse()) {
   try{Memory.patchCode(item.at,item.before.length,p=>p.writeByteArray(item.before));reuseCheck(item.at,item.before);}catch(e){failures.push(String(e));}
  }
  if(failures.length)throw Error(String(error)+'; rollback: '+failures.join('; '));
  throw error;
 }
 return {module,page,replacements,habitability};
}
let reuseKeep;
if(!cfg.fixture){reuseKeep=reuseInstall(Process.getModuleByName('stellaris.exe').base);rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length+1};}};}
