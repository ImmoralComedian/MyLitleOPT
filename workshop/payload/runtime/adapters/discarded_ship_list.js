
function bytes(p,n){return Array.from(new Uint8Array(p.readByteArray(n)));}
function check(p,expected){if(bytes(p,expected.length).some((v,i)=>v!==expected[i]))throw new Error('Code mismatch at '+p);}
function write(p,b){Memory.patchCode(p,b.length,w=>w.writeByteArray(b));check(p,b);}
const original=cfg.original,nop=[0x90,0x90,0x90,0x90,0x90];
let result;
if(cfg.smoke){
 const page=Memory.alloc(Process.pageSize);
 // Our own Windows x64 fixture: call writes through RCX; caller ignores return.
 const body=[0x48,0x83,0xec,0x28,0xe8,0x0a,0,0,0,0xb8,7,0,0,0,0x48,0x83,0xc4,0x28,0xc3,0xc7,1,1,0,0,0,0xc3];
 page.writeByteArray(body);Memory.protect(page,Process.pageSize,'r-x');
 const call=page.add(4),saved=bytes(call,5),out=Memory.alloc(4),invoke=new NativeFunction(page,'int',['pointer']);
 out.writeU32(0);const before=invoke(out),beforeWrite=out.readU32();
 write(call,nop);out.writeU32(0);const after=invoke(out),afterWrite=out.readU32();
 write(call,saved);out.writeU32(0);const restored=invoke(out),restoredWrite=out.readU32();
 if(before!==7||after!==7||restored!==7||beforeWrite!==1||afterWrite!==0||restoredWrite!==1)throw new Error('Callsite integration failed');
 result={smoke:true,before,after,restored,beforeWrite,afterWrite,restoredWrite};
 rpc.exports={report(){return result;}};
}else{
 const base=Process.getModuleByName('stellaris.exe').base,site=base.add(cfg.call_rva);
 check(base.add(cfg.context_rva),cfg.context);check(site,original);
 const state=base.add(0x3359b98).readPointer();
 if(!state.isNull()&&state.add(0xa0).readU8()===1)throw new Error('Refusing patch after simulation became active');
 if(cfg.enabled)write(site,nop);
 const expected=cfg.enabled?nop:original;
 rpc.exports={report(){
   check(site,expected);
   return {kind:'discarded_ship_list_callsite',enabled:cfg.enabled,rva:'0x'+cfg.call_rva.toString(16),
     target_rva:'0xd85830',before:original,after:bytes(site,5),verified:true,installed_before_active_simulation:true,
     disk_modified:false,hot_callbacks:0,scope:'Only this loaded process; the original disk EXE is unchanged.'};
 }};
}

rpc.exports={ready(){return {installed:true,telemetry:false};}};
