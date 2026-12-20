// Own leaf adapter. No stack, allocation, cache or simulation callback.
function jobRel(from,to){
 const delta=to.sub(from.add(4)).toInt32();
 if(!from.add(4).add(delta).equals(to))throw new Error('Job displacement out of range');
 return [delta&255,(delta>>>8)&255,(delta>>>16)&255,(delta>>>24)&255];
}
function jobCheck(at,expected){
 const got=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((v,i)=>v!==got[i]))throw new Error('Job instruction guard '+at);
}
function jobPrepare(base){
 const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.target),maxDistance:0x3fff0000});
 const code=[],branches=[];
 const emit=s=>code.push(...s.split(' ').map(v=>parseInt(v,16)));
 const address=(opcode,target)=>{emit(opcode);code.push(...jobRel(page.add(code.length),target));};
 const fallback=()=>{emit('0f 85');branches.push(code.length);emit('00 00 00 00');};
 emit('83 b9 44 07 00 00 00');fallback(); // ordinary source has no numeric entries
 emit('83 b9 fc 08 00 00 00');fallback(); // no conditional sources either
 address('4c 8d 15',base.add(cfg.debug));emit('41 80 3a 00');fallback();
 emit('48 8b 81 00 07 00 00 48 8b 40 40'); // source's actual empty method
 address('4c 8d 15',base.add(cfg.empty_method));emit('4c 39 d0');fallback();
 emit('48 8b 81 10 06 00 00 48 8b 00 48 8b 40 28');
 address('4c 8d 15',base.add(cfg.hash_method));emit('4c 39 d0');fallback();
 emit('31 c0 c3'); // no output exists; caller already removed any old bonuses
 const slow=code.length;address('e9',base.add(cfg.target));
 for(const offset of branches)code.splice(offset,4,...jobRel(page.add(offset),page.add(slow)));
 page.writeByteArray(code);Memory.protect(page,Process.pageSize,'r-x');
 return {page,code,slow};
}
function jobInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!world.isNull()&&world.add(0xa0).readU8()===1)throw new Error('Install job sources before simulation');
 for(const guard of cfg.guards)jobCheck(base.add(guard.rva),guard.bytes);
 for(const item of cfg.sites)jobCheck(base.add(item.site),item.before);
 const built=jobPrepare(base);
 for(const item of cfg.sites){
  const at=base.add(item.site),bytes=[0xe8,...jobRel(at.add(1),built.page)];
  Memory.patchCode(at,5,to=>to.writeByteArray(bytes));jobCheck(at,bytes);
 }
 return built;
}
let jobKeepAlive;
if(!cfg.fixture){
 if(Process.arch!=='x64')throw new Error('Job sources require x64');
 jobKeepAlive=jobInstall(Process.getModuleByName('stellaris.exe').base);
 rpc.exports={ready(){return {installed:true,telemetry:false,sites:cfg.sites.length};}};
}
