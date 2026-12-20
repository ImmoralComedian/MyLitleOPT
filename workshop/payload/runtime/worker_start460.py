"""Owned task-manager checkpoint: install worker gates before any worker starts."""
import ctypes as c
from ctypes import wintypes as w
import hashlib,struct
import frida,pefile
from win_owned import ChildJob,k,checked,HIGH_PRIORITY_CLASS,process_priority
DIGEST='acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38'
P=c.c_void_p
ENTRY_RVA=0x1d045d0
ENTRY_SIZE=741
ENTRY_SHA256='80908af93a4c6ab43631ba59dcfebac376ebbd7218e25bc37ef5ea6c3dacd99c'

def entry_bytes(pe):
    data=pe.get_data(ENTRY_RVA,ENTRY_SIZE)
    if len(data)!=ENTRY_SIZE or hashlib.sha256(data).hexdigest()!=ENTRY_SHA256:
        raise ValueError('Changed task-manager constructor')
    return data


class GatedChildJob(ChildJob):
    def __init__(self,args,cwd,mask=None,ideal_cpu=None,*,visible=True,priority_class=HIGH_PRIORITY_CLASS,compatibility=None):
        if mask is not None or ideal_cpu is not None or priority_class!=HIGH_PRIORITY_CLASS:
            raise ValueError('Worker startup requires OS-default affinity and High priority')
        self.compatibility=compatibility
        self.event=None;self.ready_event=None;self.session=None;self.resumed=False
        super().__init__(args,cwd,mask,ideal_cpu,visible=visible,priority_class=priority_class,start_suspended=True,lock_high_priority=True)
        try:
            self.install_entry_gate(args[0])
            super().resume()  # Initialization runs up to the task-manager constructor.
            self.wait_until_checkpoint()
            self.session=frida.attach(self.pid)
            script=self.session.create_script('''
                const base=Process.getModuleByName('stellaris.exe').base;
                if(!base.add(0x384a800).readPointer().isNull())throw Error('Worker manager already initialized');
                const add=new NativeFunction(Module.getGlobalExportByName('RtlAddFunctionTable'),'bool',['pointer','uint','uint64']);
                if(!add(ptr('%s'),1,uint64('%s')))throw Error('Startup unwind registration');
                rpc.exports={ready(){return {installed:true};}};
            '''%(hex(self.remote+0x110),self.remote))
            script.load();assert script.exports_sync.ready()['installed'];script.unload()
        except BaseException as error:
            status=self.poll()
            self.close()
            raise RuntimeError('Startup gate failed; child exit='+repr(status)+'; '+repr(error)) from error

    def wait_until_checkpoint(self):
        # A resumed process has not necessarily completed loader/CRT startup.
        # Attach only after its own main thread signals the guarded constructor.
        k.WaitForMultipleObjects.argtypes=[w.DWORD,c.POINTER(w.HANDLE),w.BOOL,w.DWORD]
        k.WaitForMultipleObjects.restype=w.DWORD
        handles=(w.HANDLE*2)(self.ready_event,self.pi.process)
        result=k.WaitForMultipleObjects(2,handles,False,30000)
        if result!=0:
            raise RuntimeError('Startup checkpoint was not reached: wait='+str(result)+' exit='+repr(self.poll()))
        k.CloseHandle(self.ready_event);self.ready_event=None

    def memory(self,address,size):
        data=c.create_string_buffer(size);got=c.c_size_t()
        checked(k.ReadProcessMemory(self.pi.process,address,data,size,c.byref(got)))
        if got.value!=size:raise RuntimeError('Incomplete startup read')
        return data.raw

    def write_memory(self,address,data):
        wrote=c.c_size_t();checked(k.WriteProcessMemory(self.pi.process,address,data,len(data),c.byref(wrote)))
        if wrote.value!=len(data):raise RuntimeError('Incomplete startup write')

    def protect(self,address,size,mode):
        old=w.DWORD();checked(k.VirtualProtectEx(self.pi.process,address,size,mode,c.byref(old)));return old.value

    def install_entry_gate(self,exe):
        raw=exe.read_bytes()
        if self.compatibility is None:
            if hashlib.sha256(raw).hexdigest()!=DIGEST:raise ValueError('Unverified startup image')
        else:
            from compatibility import check_launch_file
            check_launch_file(exe,self.compatibility)
        pe=pefile.PE(data=raw,fast_load=True);pe.parse_data_directories(directories=[1])
        imports={i.name.decode():i.address-pe.OPTIONAL_HEADER.ImageBase for d in pe.DIRECTORY_ENTRY_IMPORT
                 if d.dll.lower()==b'kernel32.dll' for i in d.imports if i.name}
        k.ReadProcessMemory.argtypes=[w.HANDLE,P,P,c.c_size_t,P]
        k.WriteProcessMemory.argtypes=[w.HANDLE,P,P,c.c_size_t,P]
        k.VirtualAllocEx.argtypes=[w.HANDLE,P,c.c_size_t,w.DWORD,w.DWORD];k.VirtualAllocEx.restype=P
        k.VirtualProtectEx.argtypes=[w.HANDLE,P,c.c_size_t,w.DWORD,P]
        k.FlushInstructionCache.argtypes=[w.HANDLE,P,c.c_size_t]
        query=c.WinDLL('ntdll').NtQueryInformationProcess
        query.argtypes=[w.HANDLE,w.ULONG,P,w.ULONG,P];query.restype=w.LONG
        info=c.create_string_buffer(48);assert query(self.pi.process,0,info,48,None)==0
        peb=struct.unpack_from('<Q',info.raw,8)[0]
        self.base=struct.unpack('<Q',self.memory(peb+0x10,8))[0]
        # Stop at the first task-manager constructor, after CRT/application
        # initialization needed by the injection library has completed.
        self.entry=self.base+ENTRY_RVA
        expected_entry=entry_bytes(pe)
        if self.memory(self.entry,ENTRY_SIZE)!=expected_entry:
            raise RuntimeError('Changed task-manager constructor in memory')
        self.before=expected_entry[:14]
        k.CreateEventW.argtypes=[P,w.BOOL,w.BOOL,w.LPCWSTR];k.CreateEventW.restype=w.HANDLE
        k.DuplicateHandle.argtypes=[w.HANDLE,w.HANDLE,w.HANDLE,P,w.DWORD,w.BOOL,w.DWORD]
        self.event=checked(k.CreateEventW(None,True,False,None));remote_event=w.HANDLE()
        checked(k.DuplicateHandle(k.GetCurrentProcess(),self.event,self.pi.process,c.byref(remote_event),0,False,2))
        self.ready_event=checked(k.CreateEventW(None,True,False,None));remote_ready=w.HANDLE()
        checked(k.DuplicateHandle(k.GetCurrentProcess(),self.ready_event,self.pi.process,c.byref(remote_ready),0,False,2))
        if 'SetEvent' not in imports:raise RuntimeError('Missing startup event import')
        self.remote=checked(k.VirtualAllocEx(self.pi.process,None,4096,0x3000,4))
        q=lambda value:struct.pack('<Q',value)
        # Win64 shadow space plus saved incoming argument registers. The wait
        # uses the game's IAT. The child event/page stay owned by this process
        # until exit, so any concurrent constructor entrant can safely wake.
        code=bytes.fromhex('4883ec48 48894c2420 4889542428 4c89442430 4c894c2438')
        code+=b'\x48\xb9'+q(remote_ready.value)+bytes.fromhex('48b8')+q(self.base+imports['SetEvent'])+b'\xff\x10'
        code+=b'\x48\xb9'+q(remote_event.value)+bytes.fromhex('baffffffff48b8')+q(self.base+imports['WaitForSingleObject'])+b'\xff\x10'
        code+=bytes.fromhex('488b4c2420 488b542428 4c8b442430 4c8b4c2438 4883c448 ff2500000000')+q(self.entry)
        self.write_memory(self.remote,code)
        self.write_memory(self.remote+0x100,bytes.fromhex('0104010004820000'))
        self.write_memory(self.remote+0x110,struct.pack('<III',0,len(code),0x100))
        self.protect(self.remote,4096,0x20)
        old=self.protect(self.entry,14,0x40)
        try:self.write_memory(self.entry,b'\xff\x25\0\0\0\0'+q(self.remote))
        finally:self.protect(self.entry,14,old)
        checked(k.FlushInstructionCache(self.pi.process,None,0))

    def resume(self):
        if self.resumed:raise RuntimeError('Game entry was already released')
        # The main thread is blocked inside WaitForSingleObject while the exact
        # original entry bytes are restored. No spin loop or polling helper.
        old=self.protect(self.entry,14,0x40)
        try:self.write_memory(self.entry,self.before)
        finally:self.protect(self.entry,14,old)
        assert self.memory(self.entry,14)==self.before
        checked(k.FlushInstructionCache(self.pi.process,self.entry,14))
        if self.priority_policy=='normal_uac_declined':
            # Keep the game's own scheduling; cancellation must not be undone.
            self.priority_class=process_priority(self.pi.process,None)
        else:
            self.priority_class=process_priority(self.pi.process,HIGH_PRIORITY_CLASS)
            k.GetThreadPriority.argtypes=[w.HANDLE];k.GetThreadPriority.restype=c.c_int
            if k.GetThreadPriority(self.pi.thread)!=2:
                raise RuntimeError('Main-thread priority15 changed during startup')
        k.SetEvent.argtypes=[w.HANDLE];checked(k.SetEvent(self.event));self.resumed=True
        k.CloseHandle(self.event);self.event=None

    def close(self):
        if self.ready_event:k.CloseHandle(self.ready_event);self.ready_event=None
        if self.event:k.CloseHandle(self.event);self.event=None
        super().close()
