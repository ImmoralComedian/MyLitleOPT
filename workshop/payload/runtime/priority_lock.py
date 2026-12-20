"""One elevated setup operation; the ordinary launcher retains the job handle."""
import ctypes as c
from ctypes import wintypes as w
import hashlib,re
from pathlib import Path
from win_owned import k,Extended,checked,HIGH_PRIORITY_CLASS

HELPER_SHA256='53ea59cd699d84572127247214137e724acce093c2e76fc98a0f21507a84e7f8'
class ShellExecuteInfo(c.Structure):
    _fields_=[('size',w.DWORD),('mask',w.ULONG),('window',w.HWND),('verb',w.LPCWSTR),
              ('file',w.LPCWSTR),('parameters',w.LPCWSTR),('directory',w.LPCWSTR),
              ('show',c.c_int),('instance',w.HINSTANCE),('id_list',w.LPVOID),
              ('class_name',w.LPCWSTR),('class_key',w.HKEY),('hotkey',w.DWORD),
              ('icon',w.HANDLE),('process',w.HANDLE)]

def configure(job,name,thread,tid,game=None):
    if not re.fullmatch(r'Local\\MyLitleOPT\.Priority\.[0-9a-f]{32}',name):
        raise ValueError('Invalid MyLitleOPT priority job')
    if not isinstance(tid,int) or not 0<tid<1000000000:
        raise ValueError('Invalid primary thread ID')
    from priority_preference import Preference
    preference=Preference(game) if game is not None else None
    if preference is not None and not preference.enabled:return False
    helper=Path(__file__).with_name('MyLitleOPT-Priority.exe')
    if hashlib.sha256(helper.read_bytes()).hexdigest()!=HELPER_SHA256:
        raise ValueError('Repair.cmd: MyLitleOPT-Priority.exe')
    shell=c.WinDLL('shell32',use_last_error=True)
    shell.ShellExecuteExW.argtypes=[c.POINTER(ShellExecuteInfo)];shell.ShellExecuteExW.restype=w.BOOL
    request=ShellExecuteInfo();request.size=c.sizeof(request);request.mask=0x40|0x100
    request.verb='runas';request.file=str(helper);request.parameters='"'+name+'" '+str(tid)
    request.directory=str(helper.parent);request.show=0
    if not shell.ShellExecuteExW(c.byref(request)):
        error=c.get_last_error()
        if request.process:k.CloseHandle(request.process)
        # Declining UAC is optional; a started/failed helper is a different case.
        if error==1223 and not request.process:
            if preference is not None:
                try:preference.decline()
                except OSError as error:
                    # The game still starts if Windows denies saving this optional choice.
                    import sys
                    print('Could not remember priority decline: '+str(error),file=sys.stderr)
            return False
        raise c.WinError(error)
    if not request.process:raise RuntimeError('No MyLitleOPT priority helper process')
    try:
        state=k.WaitForSingleObject(request.process,30000)
        if state==258:raise TimeoutError('MyLitleOPT priority helper did not finish')
        if state!=0:raise c.WinError(c.get_last_error())
        code=w.DWORD();checked(k.GetExitCodeProcess(request.process,c.byref(code)))
        if code.value:raise c.WinError(code.value)
    finally:k.CloseHandle(request.process)
    limit=Extended();checked(k.QueryInformationJobObject(job,9,c.byref(limit),c.sizeof(limit),None))
    if not limit.basic.flags&0x20 or limit.basic.priority!=HIGH_PRIORITY_CLASS:
        raise RuntimeError('Windows did not lock MyLitleOPT High priority')

    k.GetThreadPriority.argtypes=[w.HANDLE];k.GetThreadPriority.restype=c.c_int
    if k.GetThreadPriority(thread)!=2:
        raise RuntimeError('Windows did not apply MyLitleOPT main-thread priority15')
    return True
