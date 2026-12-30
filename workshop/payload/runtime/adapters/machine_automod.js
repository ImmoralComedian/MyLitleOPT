// No callbacks or JavaScript run in the simulation. Native branches only.
function bytesCheck(at,expected){
 const got=new Uint8Array(at.readByteArray(expected.length));
 if(expected.some((n,i)=>n!==got[i]))throw Error('Machine51 guard '+at);
}
function relative(from,to){
 const d=to.sub(from.add(4)).toInt32();
 if(!from.add(4).add(d).equals(to))throw Error('Machine51 displacement');
 return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
}
function gateCode(base,page,g){
 const code=[],fix=[],labels={};
 const emit=s=>code.push(...s.split(' ').map(v=>parseInt(v,16)));
 const rel=(op,to)=>{emit(op);code.push(...relative(page.add(code.length),to));};
 const label=n=>labels[n]=code.length;
 const jump=(op,n)=>{emit(op);fix.push([code.length,n]);code.push(0,0,0,0);};
 // RAX/RCX/RDX are dead at both inspected boundaries. R8..R15 and the native
 // stack stay intact. No floating-point scratch register or new stack frame.
 rel('48 8b 05',base.add(cfg.world));emit('48 85 c0');jump('0f 84','original');
 emit('80 b8 a0 00 00 00 01');jump('0f 85','original');
 emit('80 3d');code.push(...relative(page.add(code.length),base.add(cfg.loading).sub(1)));emit('00');
 jump('0f 85','original');
 emit('8b 80 c4 00 00 00 31 d2 b9 10 0e 00 00 f7 f1 85 d2');jump('0f 84','original');
 // Conditional transfers avoid being mistaken for stack-restoring epilogs.
 emit('48 85 e4');rel('0f 85',base.add(g.skip));emit('0f 0b');
 label('original');code.push(...g.before);emit('48 85 e4');rel('0f 85',base.add(g.resume));emit('0f 0b');
 for(const [at,name] of fix){const d=labels[name]-at-4;code.splice(at,4,d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255);}
 return code;
}
function machineInstall(base){
 const world=base.add(cfg.world).readPointer();
 if(!cfg.fixture&&!world.isNull()&&world.add(0xa0).readU8()===1)throw Error('Install before simulation');
 for(const g of cfg.guards)bytesCheck(base.add(g.rva),g.bytes);
 for(const s of [...cfg.gates,...cfg.static,...cfg.sites])bytesCheck(base.add(s.site),s.before);
 const dll=Module.load(cfg.native.path);
 if(new NativeFunction(dll.getExportByName('configure'),'uint',['pointer'])(base)!==1)throw Error('Machine51 configure');
 const page=Memory.alloc(Process.pageSize,{near:base.add(cfg.gates[0].site),maxDistance:0x3fff0000});
 const patches=[],table=Memory.alloc(24),codes=[];
 cfg.gates.forEach((g,i)=>{
  const offset=i*256,p=page.add(offset),code=gateCode(base,p,g);p.writeByteArray(code);codes.push(code);
  [offset,offset+code.length,0x300].forEach((v,k)=>table.add(i*12+k*4).writeU32(v));
  const after=[0xe9,...relative(base.add(g.site+1),p)];while(after.length<g.before.length)after.push(0x90);
  patches.push({...g,after});
 });
 page.add(0x300).writeByteArray(cfg.unwind);
 const relay=page.add(0x280);relay.writeByteArray([0xff,0x25,0,0,0,0]);relay.add(6).writePointer(dll.getExportByName('commit_assignment'));
 const call=cfg.sites[0];patches.push({...call,after:[0xe8,...relative(base.add(call.site+1),relay)]});
 patches.push(...cfg.static);Memory.protect(page,Process.pageSize,'r-x');
 const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'uint8',['pointer','uint','pointer']);
 if(!add(table,2,page))throw Error('Machine51 unwind');
 const done=[];
 try{if(!cfg.omit169.includes(32))for(const p of patches){done.push(p);Memory.patchCode(base.add(p.site),p.after.length,q=>q.writeByteArray(p.after));bytesCheck(base.add(p.site),p.after);}}
 catch(e){for(const p of done.reverse())Memory.patchCode(base.add(p.site),p.before.length,q=>q.writeByteArray(p.before));new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'uint8',['pointer'])(table);throw e;}
 return {dll,page,table,patches,codes};
}
let machineKeep;
if(!cfg.fixture){machineKeep=machineInstall(Process.getModuleByName('stellaris.exe').base);rpc.exports={ready:()=>({installed:true,telemetry:false,sites:5,automodding_period_days:3600})};}
