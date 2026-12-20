"""A single bounded Windows job; kill owned descendants on controller death.

No process discovered by inventory is ever terminated. Only a suspended child
created here is assigned to our job before any application code can run.
"""
import ctypes as c
from ctypes import wintypes as w
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import time
import uuid

k = c.WinDLL('kernel32', use_last_error=True)
NORMAL_PRIORITY_CLASS=0x20
HIGH_PRIORITY_CLASS=0x80
def sig(name, args, result=w.BOOL):
    fn = getattr(k, name); fn.argtypes = args; fn.restype = result; return fn
def checked(value):
    if not value: raise c.WinError(c.get_last_error())
    return value
class SI(c.Structure):
    _fields_=[('cb',w.DWORD),('reserved',w.LPWSTR),('desktop',w.LPWSTR),('title',w.LPWSTR),
              ('x',w.DWORD),('y',w.DWORD),('xs',w.DWORD),('ys',w.DWORD),('xc',w.DWORD),('yc',w.DWORD),
              ('fill',w.DWORD),('flags',w.DWORD),('show',w.WORD),('reserved2',w.WORD),('reservedp',w.LPVOID),
              ('stdin',w.HANDLE),('stdout',w.HANDLE),('stderr',w.HANDLE)]
class PI(c.Structure):
    _fields_=[('process',w.HANDLE),('thread',w.HANDLE),('pid',w.DWORD),('tid',w.DWORD)]
class Basic(c.Structure):
    _fields_=[('process_time',c.c_longlong),('job_time',c.c_longlong),('flags',w.DWORD),
              ('min_ws',c.c_size_t),('max_ws',c.c_size_t),('active_limit',w.DWORD),
              ('affinity',c.c_size_t),('priority',w.DWORD),('scheduling',w.DWORD)]
class IO(c.Structure):
    _fields_=[(n,c.c_ulonglong) for n in ('read_ops','write_ops','other_ops','read_bytes','write_bytes','other_bytes')]
class Extended(c.Structure):
    _fields_=[('basic',Basic),('io',IO),('process_memory',c.c_size_t),('job_memory',c.c_size_t),
              ('peak_process',c.c_size_t),('peak_job',c.c_size_t)]
class PE(c.Structure):
    _fields_=[('size',w.DWORD),('usage',w.DWORD),('pid',w.DWORD),('heap',c.c_size_t),('module',w.DWORD),
              ('threads',w.DWORD),('parent',w.DWORD),('priority',w.LONG),('flags',w.DWORD),('exe',w.WCHAR*260)]
class Processor(c.Structure):
    _fields_=[('group',w.WORD),('number',c.c_ubyte),('reserved',c.c_ubyte)]

sig('CloseHandle',[w.HANDLE]);sig('CreateJobObjectW',[w.LPVOID,w.LPCWSTR],w.HANDLE)
sig('SetInformationJobObject',[w.HANDLE,c.c_int,w.LPVOID,w.DWORD])
sig('QueryInformationJobObject',[w.HANDLE,c.c_int,w.LPVOID,w.DWORD,w.LPVOID])
sig('AssignProcessToJobObject',[w.HANDLE,w.HANDLE]);sig('TerminateJobObject',[w.HANDLE,w.UINT])
sig('CreateProcessW',[w.LPCWSTR,w.LPWSTR,w.LPVOID,w.LPVOID,w.BOOL,w.DWORD,w.LPVOID,w.LPCWSTR,c.POINTER(SI),c.POINTER(PI)])
sig('ResumeThread',[w.HANDLE],w.DWORD);sig('WaitForSingleObject',[w.HANDLE,w.DWORD],w.DWORD)
sig('GetExitCodeProcess',[w.HANDLE,c.POINTER(w.DWORD)])
sig('GetPriorityClass',[w.HANDLE],w.DWORD)
sig('TerminateProcess',[w.HANDLE,w.UINT]);sig('SetThreadIdealProcessorEx',[w.HANDLE,c.POINTER(Processor),w.LPVOID])
sig('GetLogicalProcessorInformationEx',[c.c_int,w.LPVOID,c.POINTER(w.DWORD)])
sig('GetProcessAffinityMask',[w.HANDLE,c.POINTER(c.c_size_t),c.POINTER(c.c_size_t)])
sig('GetCurrentProcess',[],w.HANDLE)
sig('CreateToolhelp32Snapshot',[w.DWORD,w.DWORD],w.HANDLE)
sig('Process32FirstW',[w.HANDLE,c.POINTER(PE)]);sig('Process32NextW',[w.HANDLE,c.POINTER(PE)])

def inventory():
    h=k.CreateToolhelp32Snapshot(2,0)
    if h==c.c_void_p(-1).value:raise c.WinError(c.get_last_error())
    try:
        e=PE();e.size=c.sizeof(e);ok=k.Process32FirstW(h,c.byref(e));rows=[]
        while ok:
            rows.append({'pid':e.pid,'parent':e.parent,'exe':e.exe,'threads':e.threads})
            ok=k.Process32NextW(h,c.byref(e))
        return rows
    finally:k.CloseHandle(h)

def topology():
    size=w.DWORD();k.GetLogicalProcessorInformationEx(0,None,c.byref(size))
    if not size.value:raise c.WinError(c.get_last_error())
    buf=c.create_string_buffer(size.value)
    checked(k.GetLogicalProcessorInformationEx(0,buf,c.byref(size)))
    cores=[];p=0
    while p<size.value:
        relationship,length=struct.unpack_from('<II',buf.raw,p)
        if relationship==0:
            groups=struct.unpack_from('<H',buf.raw,p+30)[0]
            masks=[]
            for j in range(groups):
                mask,group=struct.unpack_from('<QH',buf.raw,p+32+16*j)
                masks.append({'group':group,'mask':mask,'cpus':[i for i in range(64) if mask>>i&1]})
            cores.append(masks)
        if length<8:raise ValueError('Malformed topology')
        p+=length
    affinity=c.c_size_t();system=c.c_size_t()
    checked(k.GetProcessAffinityMask(k.GetCurrentProcess(),c.byref(affinity),c.byref(system)))
    # User revoked the eight-CPU/second-core policy on 2026-11-12.
    # Report the allowed processors; the normal launcher applies no affinity cap.
    selected=[i for i in range(64) if affinity.value>>i&1]
    return {'cores':cores,'selected_cpus':selected,'mask':affinity.value,'ideal_cpu':None,
            'policy':'OS scheduling, all inherited processors'}

def process_priority(handle,expected):
    actual=checked(k.GetPriorityClass(handle))
    if expected is not None and actual!=expected:
        raise RuntimeError('Requested process priority was not applied')
    return actual

class ChildJob:
    def __init__(self,args,cwd,mask=None,ideal_cpu=None,*,visible=False,priority_class=None,start_suspended=False,lock_high_priority=False):
        if priority_class not in (None,NORMAL_PRIORITY_CLASS,HIGH_PRIORITY_CLASS):
            raise ValueError('Only default, Normal or High process priority is supported')
        if lock_high_priority and (priority_class!=HIGH_PRIORITY_CLASS or mask is not None or ideal_cpu is not None):
            raise ValueError('Locked High requires OS-default affinity')
        self.priority_policy='job_high_main15_workers13' if lock_high_priority else 'startup_only'
        self.job=None;self.pi=PI();self.closed=False;self.owned_seen=set()
        name='Local\\MyLitleOPT.Priority.'+uuid.uuid4().hex if lock_high_priority else None
        self.job=checked(k.CreateJobObjectW(None,name))
        try:
            limit=Extended();limit.basic.flags=0x2000|0x8|0x400
            limit.basic.active_limit=4
            if mask is not None:
                if mask<=0:raise ValueError('Affinity must be positive, or None for OS scheduling')
                limit.basic.flags|=0x10;limit.basic.affinity=mask
            checked(k.SetInformationJobObject(self.job,9,c.byref(limit),c.sizeof(limit)))
            si=SI();si.cb=c.sizeof(si);si.flags=1;si.show=5 if visible else 0
            # Stay at Normal until elevation is accepted; no boost on refusal.
            initial_priority=NORMAL_PRIORITY_CLASS if lock_high_priority else priority_class
            flags=(0x4 if visible else 0x4|0x08000000)|(initial_priority or 0)
            cmd=c.create_unicode_buffer(subprocess.list2cmdline([str(a) for a in args]))
            checked(k.CreateProcessW(str(args[0]),cmd,None,None,False,flags,None,str(cwd),c.byref(si),c.byref(self.pi)))
            self.owned_seen.add(self.pi.pid)
            checked(k.AssignProcessToJobObject(self.job,self.pi.process))
            if lock_high_priority:
                from priority_lock import configure
                if configure(self.job,name,self.pi.thread,self.pi.tid,game=args[0]) is False:
                    self.priority_policy='normal_uac_declined'
                    priority_class=NORMAL_PRIORITY_CLASS
            self.priority_class=process_priority(self.pi.process,priority_class)
            if ideal_cpu is not None:
                checked(k.SetThreadIdealProcessorEx(self.pi.thread,c.byref(Processor(0,ideal_cpu,0)),None))
            if not start_suspended:self.resume()
        except BaseException:
            if self.pi.process:k.TerminateProcess(self.pi.process,1)
            self.close();raise
    def resume(self):
        if k.ResumeThread(self.pi.thread)==0xffffffff:raise c.WinError(c.get_last_error())
    @property
    def pid(self):return self.pi.pid
    @property
    def tid(self):return self.pi.tid
    def poll(self):
        status=w.DWORD();checked(k.GetExitCodeProcess(self.pi.process,c.byref(status)))
        return None if status.value==259 else status.value
    def members(self):
        # JobObjectBasicProcessIdList: DWORD assigned, DWORD returned, ULONG_PTR PIDs.
        buf=c.create_string_buffer(8+8*16)
        checked(k.QueryInformationJobObject(self.job,3,buf,len(buf),None))
        assigned,count=struct.unpack_from('<II',buf.raw)
        if count>16:raise RuntimeError('Unexpected job process count')
        members=list(struct.unpack_from('<'+'Q'*count,buf.raw,8));self.owned_seen.update(members)
        return members
    def graceful(self):
        u=c.WinDLL('user32',use_last_error=True)
        cbtype=c.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
        u.EnumWindows.argtypes=[cbtype,w.LPARAM]
        u.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)]
        u.PostMessageW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM]
        @cbtype
        def visit(hwnd,param):
            pid=w.DWORD();u.GetWindowThreadProcessId(hwnd,c.byref(pid))
            if pid.value==self.pid:u.PostMessageW(hwnd,0x10,0,0)
            return True
        if self.poll() is None:
            u.EnumWindows(visit,0);k.WaitForSingleObject(self.pi.process,6000)
    def close(self):
        if self.closed:return
        self.closed=True
        members=[]
        if self.job:
            try:members=self.members()
            except OSError:pass
            k.CloseHandle(self.job);self.job=None
        if self.pi.process:
            k.WaitForSingleObject(self.pi.process,10000)
            k.CloseHandle(self.pi.process);self.pi.process=None
        if self.pi.thread:k.CloseHandle(self.pi.thread);self.pi.thread=None
        members=sorted(self.owned_seen)
        end=time.monotonic()+5
        while time.monotonic()<end:
            alive={r['pid'] for r in inventory()}
            if not alive.intersection(members):break
            time.sleep(.05)
        self.cleanup={'owned_pids':members,'remaining_owned_pids':sorted(alive.intersection(members)) if members else []}
        if self.cleanup['remaining_owned_pids']:raise RuntimeError('Owned job members still visible after close')
    def __enter__(self):return self
    def __exit__(self,*args):self.close()

def self_test(directory):
    directory=Path(directory);directory.mkdir(parents=True,exist_ok=True)
    marker=directory/'children.json';controller_file=directory/'controller.py'
    code="import subprocess,sys,time,json; from pathlib import Path; child=subprocess.Popen([sys.executable,'-c','import time; time.sleep(60)']); Path(sys.argv[1]).write_text(json.dumps({'pid':__import__('os').getpid(),'child':child.pid})); time.sleep(60)"
    controller_file.write_text('import sys,time\nfrom pathlib import Path\nsys.path.insert(0,'+repr(str(Path(__file__).parent))+')\nfrom win_owned import ChildJob,topology\nj=ChildJob([sys.executable,"-c",'+repr(code)+','+repr(str(marker))+'],Path.cwd(),topology()["mask"])\ntime.sleep(60)\n',encoding='utf-8')
    controller=subprocess.Popen([sys.executable,str(controller_file)],creationflags=0x08000000)
    record=None
    try:
        end=time.monotonic()+10
        while time.monotonic()<end:
            if marker.exists():record=json.loads(marker.read_text());break
            if controller.poll() is not None:raise RuntimeError('Controller failed')
            time.sleep(.05)
        if record is None:raise TimeoutError('No child marker')
        controller.kill();controller.wait(timeout=10)
        end=time.monotonic()+5
        while time.monotonic()<end:
            alive={r['pid'] for r in inventory()}
            if not ({record['pid'],record['child']}&alive):break
            time.sleep(.05)
        result={'controller_killed':True,'child':record,'remaining':sorted({record['pid'],record['child']}&alive),'topology':topology()}
        (directory/'result.json').write_text(json.dumps(result,indent=2))
        if result['remaining']:raise RuntimeError('Job cleanup failed')
        return result
    finally:
        if controller.poll() is None:controller.kill();controller.wait(timeout=10)

if __name__=='__main__':
    if len(sys.argv)>1:print(json.dumps(self_test(sys.argv[1]),indent=2))
    else:print(json.dumps({'topology':topology(),'relevant_processes':[r for r in inventory() if any(n in r['exe'].lower() for n in ('stellaris','python','java','frida'))]},indent=2))
