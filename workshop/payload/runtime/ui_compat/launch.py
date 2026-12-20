"""One launcher owns generated files for the lifetime of its game process."""
from contextlib import contextmanager
import ctypes as c
from ctypes import wintypes as w

class LaunchBusy(RuntimeError):
    pass

@contextmanager
def launch_lock():
    kernel=c.WinDLL('kernel32',use_last_error=True)
    kernel.CreateMutexW.argtypes=[c.c_void_p,w.BOOL,w.LPCWSTR]
    kernel.CreateMutexW.restype=w.HANDLE
    kernel.WaitForSingleObject.argtypes=[w.HANDLE,w.DWORD]
    kernel.WaitForSingleObject.restype=w.DWORD
    kernel.ReleaseMutex.argtypes=[w.HANDLE]
    kernel.CloseHandle.argtypes=[w.HANDLE]
    handle=kernel.CreateMutexW(None,False,'Local\\MyLitleOPT_Stellaris_Launch')
    if not handle:raise c.WinError(c.get_last_error())
    acquired=False
    try:
        result=kernel.WaitForSingleObject(handle,0)
        if result==258:raise LaunchBusy('MyLitleOPT is already launching or running Stellaris.')
        if result not in (0,128):raise c.WinError(c.get_last_error())
        acquired=True
        yield
    finally:
        if acquired:kernel.ReleaseMutex(handle)
        kernel.CloseHandle(handle)
