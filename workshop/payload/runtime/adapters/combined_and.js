if(Process.arch!=='x64')throw new Error('Windows x64 required');
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,b){if(bytes(p,b.length).some((v,i)=>v!==b[i]))throw new Error('Code mismatch '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
function rel32(d){return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];}
function jump(from,to){const d=to.sub(from.add(5)).toInt32();if(!from.add(5).add(d).equals(to))throw new Error('Jump out of range');return [0xe9,...rel32(d)];}
const addTable=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'uint8',['pointer','uint','pointer']);
const deleteTable=new NativeFunction(Module.getGlobalExportByName('RtlDeleteFunctionTable'),'uint8',['pointer']);
function prepare(target){
 const saved=bytes(target,5),page=Memory.alloc(Process.pageSize,{near:target,maxDistance:0x7fff0000});
 const code=[],branches=[];
 if(cfg.empty)code.push(0x83,0xb9,0x8c,0,0,0,0,0x7f,3,0xb0,1,0xc3); // signed count <= 0: true, leaf
 function fallbackBranch(){branches.push(code.length);code.push(0x0f,0x85,0,0,0,0);}
 code.push(0x83,0xb9,0x8c,0,0,0,1);fallbackBranch(); // exactly one child
 code.push(0x80,0x79,8,0);fallbackBranch(); // no inline scope
 code.push(0x48,0x83,0x79,0x30,0);fallbackBranch(); // no inherited scope
 const frameBegin=code.length;
 code.push(0x48,0x83,0xec,0x28); // Windows shadow space + alignment
 code.push(0x48,0x8b,0x89,0x80,0,0,0,0x48,0x8b,0x09,0x48,0x8b,0x01);
 code.push(0xff,0x50,0x10); // child->virtual_eval(child, original RDX)
 const afterCall=code.length;
 code.push(0x84,0xc0,0x0f,0x95,0xc0); // normalize any nonzero byte to 1
 const epilog=code.length;
 code.push(0x48,0x83,0xc4,0x28,0xc3);
 const frameEnd=code.length,fallback=code.length;
 code.push(...saved,...jump(page.add(code.length+saved.length),target.add(5)));
 for(const b of branches)code.splice(b+2,4,...rel32(fallback-(b+6)));
 page.writeByteArray(code);
 // UNWIND_INFO v1: 4-byte prolog, one UWOP_ALLOC_SMALL: 4*8+8 = 40 bytes.
 page.add(0x100).writeByteArray([1,4,1,0,4,0x42,0,0]);
 const table=Memory.alloc(12);table.writeU32(frameBegin);table.add(4).writeU32(frameEnd);table.add(8).writeU32(0x100);
 Memory.protect(page,Process.pageSize,'r-x');
 if(!addTable(table,1,page))throw new Error('RtlAddFunctionTable failed');
 return {page,saved,patch:jump(target,page),code,table,frameBegin,frameEnd,afterCall,epilog};
}
let keepAlive;
if(cfg.smoke){
 const state=Memory.alloc(8);
 const fake=new CModule(`
 typedef unsigned char U8; typedef U8 (*Eval)(char *,U8); extern int original_calls[];
 U8 child(char *obj,U8 value){(*(int *)(obj+8))++;return value;}
 U8 original(char *obj,U8 value){
  original_calls[0]++;int n=*(int *)(obj+0x8c);char **children=*(char ***)(obj+0x80);
  for(int i=0;i<n;i++){char *c=children[i];Eval fn=(Eval)(*(void ***)c)[2];if(!fn(c,value))return 0;}
  return 1;
 }`,{original_calls:state});
 const page=Memory.alloc(Process.pageSize),obj=Memory.alloc(160),child=Memory.alloc(64),vtable=Memory.alloc(24),children=Memory.alloc(16);
 vtable.add(16).writePointer(fake.child);child.writePointer(vtable);children.writePointer(child);children.add(8).writePointer(child);obj.add(0x80).writePointer(children);
 page.writeByteArray([0x48,0x89,0x5c,0x24,0x10,0xff,0x25,0,0,0,0]);page.add(11).writePointer(fake.original);
 Memory.protect(page,Process.pageSize,'r-x');keepAlive=prepare(page);
 const invoke=new NativeFunction(page,'uint8',['pointer','uint8']);
 const cases=[[-2147483648,0,0,0],[0,0,0,0],[1,0,0,0],[1,0,0,1],[1,0,0,2],[1,0,0,255],[2,0,0,0],[2,0,0,1],[1,1,0,1],[1,0,1,1]];
 if(cfg.empty)cases.push([-1,0,0,255],[0,1,1,0],[-2147483648,1,1,255]);
 function evaluate(){return cases.map(([n,flag,scope,v])=>{
  obj.add(0x8c).writeS32(n);obj.add(8).writeU8(flag);obj.add(0x30).writePointer(scope?obj:ptr(0));child.add(8).writeS32(0);state.writeS32(0);
  const value=invoke(obj,v);return {value,child_calls:child.add(8).readS32(),original_calls:state.readS32()};
 });}
 const before=evaluate();write(page,keepAlive.patch);const after=evaluate();write(page,keepAlive.saved);const restored=evaluate();
 for(let i=0;i<cases.length;i++){
  const same=(a,b)=>a.value===b.value&&a.child_calls===b.child_calls;
  const fast=(cfg.empty&&cases[i][0]<=0)||(cases[i][0]===1&&cases[i][1]===0&&cases[i][2]===0);
  if(!same(before[i],after[i])||!same(before[i],restored[i])||after[i].original_calls!==(fast?0:1))throw new Error('Singleton equivalence failed '+i);
 }
 const lookup=new NativeFunction(Module.getGlobalExportByName('RtlLookupFunctionEntry'),'pointer',['pointer','pointer','pointer']);
 const unwind=new NativeFunction(Module.getGlobalExportByName('RtlVirtualUnwind'),'pointer',['uint','pointer','pointer','pointer','pointer','pointer','pointer','pointer']);
 const imageBase=Memory.alloc(8),ctx=Memory.alloc(1232),stack=Memory.alloc(128),handler=Memory.alloc(8),establisher=Memory.alloc(8);
 const postRsp=stack.add(32),returnAddress=ptr('0x12345678');postRsp.add(40).writePointer(returnAddress);
 const unwindCases=[{offset:keepAlive.frameBegin,allocated:false},{offset:keepAlive.frameBegin+4,allocated:true},
  {offset:keepAlive.afterCall,allocated:true},{offset:keepAlive.epilog,allocated:true},{offset:keepAlive.frameEnd-1,allocated:false}];
 for(const item of unwindCases){
  const pc=keepAlive.page.add(item.offset),entry=lookup(pc,imageBase,ptr(0));
  if(entry.isNull()||!imageBase.readPointer().equals(keepAlive.page))throw new Error('Unwind registration missing');
  ctx.writeByteArray(Array(1232).fill(0));ctx.add(0x30).writeU32(0x1081b1);ctx.add(0x98).writePointer(item.allocated?postRsp:postRsp.add(40));ctx.add(0xf8).writePointer(pc);
  unwind(0,keepAlive.page,pc,entry,ctx,handler,establisher,ptr(0));
  if(!ctx.add(0x98).readPointer().equals(postRsp.add(48))||!ctx.add(0xf8).readPointer().equals(returnAddress))throw new Error('Unwind restoration failed '+item.offset);
 }
 if(!deleteTable(keepAlive.table))throw new Error('Unwind deregistration failed');
 const report={smoke:true,includes_empty:!!cfg.empty,cases,before,after,restored,unwind_cases:unwindCases,unwind_passed:true,stub_bytes:keepAlive.code.length};
 rpc.exports={report(){return report;}};
}else{
 const base=Process.getModuleByName('stellaris.exe').base,target=base.add(0x3de720);check(target,cfg.prefix);
 const state=base.add(0x3359b98).readPointer();
 if(!state.isNull()&&state.add(0xa0).readU8()===1)throw new Error('Refusing install after simulation became active');
 keepAlive=prepare(target);if(cfg.enabled)write(target,keepAlive.patch);
 const expected=cfg.enabled?keepAlive.patch:keepAlive.saved;
 rpc.exports={report(){
  check(target,expected);check(keepAlive.page,keepAlive.code);
  return {kind:cfg.empty?'empty_and_single_combined_fastpath':'single_unscoped_and_fastpath',enabled:cfg.enabled,rva:'0x3de720',before:keepAlive.saved,after:bytes(target,5),includes_empty:!!cfg.empty,
   stub_bytes:keepAlive.code.length,unwind_registered:true,verified:true,hot_callbacks:0,disk_modified:false,
   behavior:(cfg.empty?'Signed child count <= 0 returns true. ':'')+'Exactly one child, no inline or inherited scope: invoke original child once and normalize bool. Other cases run original parent.',installed_before_active_simulation:true};
 }};
}

rpc.exports={ready(){return {installed:true,telemetry:false};}};
