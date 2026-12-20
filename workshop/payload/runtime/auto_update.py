"""Hand off a verified local Workshop update before starting the game."""
import ctypes as c
import base64
from ctypes import wintypes as w
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
from content import ID, atomic, child, digest, read

def regular(path):
    path=Path(path).absolute()
    for p in (path,*path.parents):
        if p.is_symlink() or p.is_junction():raise ValueError('Linked update path: '+str(p))
    return path

def checked_file(root,rel):
    # Match the installer's relative-path rules, including Windows ADS and aliases.
    if not isinstance(rel,str) or not rel or any(not p or p in ('.','..') or p.rstrip(' .')!=p or
        any(ch in p for ch in '\\:*?"<>|') or any(ord(ch)<32 for ch in p) for p in rel.split('/')):
        raise ValueError('Invalid update path: '+str(rel))
    return regular(child(root,rel))

def validate(source,marker,game):
    source=regular(source);manifest=read(source/'release.json')
    if manifest.get('id')!=ID or manifest.get('schema')!=1:raise ValueError('Unknown update package format')
    files=manifest['files'];seen=set()
    for name,h in files.items():
        path=checked_file(source/'payload',name)
        if name.casefold() in seen or name.casefold()=='install-state.json':raise ValueError('Reserved or duplicate update file')
        seen.add(name.casefold())
        if digest(path.read_bytes())!=h:raise ValueError('Incomplete Workshop download: '+name)
    edition=read(source/'payload/runtime/edition.json')
    for record in (manifest,edition,read(source/'mylitleopt.package.json')):
        if any(record.get(k)!=marker.get(k) for k in ('build','version','game_sha256')):
            raise ValueError('Workshop package changed or has mixed metadata')
    selective=edition.get('compatibility_schema')==1
    if selective:
        for record in (manifest,marker):
            if any(record.get(k)!=edition.get(k) for k in ('compatibility_schema','compatibility_sha256')):
                raise ValueError('Mixed compatibility metadata')
        policy=source/'payload/runtime/compatibility.json'
        if digest(policy.read_bytes())!=edition['compatibility_sha256'] or read(policy).get('schema')!=1:
            raise ValueError('Damaged compatibility catalog')
    if not selective and manifest['game_sha256']!=digest(game.read_bytes()):raise ValueError('Unsupported stellaris.exe')
    if digest((source/'MyLitleOPT-Setup.exe').read_bytes())!=files['MyLitleOPT-Setup.exe']:
        raise ValueError('Damaged Workshop installer')
    return manifest

def process_identity(pid):
    kernel=c.WinDLL('kernel32',use_last_error=True)
    kernel.OpenProcess.argtypes=[w.DWORD,w.BOOL,w.DWORD];kernel.OpenProcess.restype=w.HANDLE
    kernel.GetProcessTimes.argtypes=[w.HANDLE,*([c.POINTER(w.FILETIME)]*4)]
    kernel.QueryFullProcessImageNameW.argtypes=[w.HANDLE,w.DWORD,w.LPWSTR,c.POINTER(w.DWORD)]
    kernel.CloseHandle.argtypes=[w.HANDLE]
    handle=kernel.OpenProcess(0x1000,False,pid)
    if not handle:raise c.WinError(c.get_last_error())
    try:
        created,ended,kt,ut=(w.FILETIME() for _ in range(4));name=c.create_unicode_buffer(32768);size=w.DWORD(len(name))
        if not kernel.GetProcessTimes(handle,c.byref(created),c.byref(ended),c.byref(kt),c.byref(ut)):raise c.WinError(c.get_last_error())
        if not kernel.QueryFullProcessImageNameW(handle,0,name,c.byref(size)):raise c.WinError(c.get_last_error())
        return dict(pid=pid,created=(created.dwHighDateTime<<32)|created.dwLowDateTime,image=name.value)
    finally:kernel.CloseHandle(handle)

def begin(runtime,profile,rel,marker,args):
    from ui_compat.selection import descriptor
    from setup_notice import game_language
    runtime=Path(runtime).resolve();game=runtime.parents[1]/'stellaris.exe'
    info=descriptor(profile,rel,0);source=Path(info['path']).resolve()
    if read(source/'mylitleopt.package.json')!=marker:raise ValueError('Selected Workshop package changed')
    manifest=validate(source,marker,game)
    receipt=read(runtime.parent/'install-state.json')
    if receipt.get('id')!=ID:raise ValueError('Unknown installed mod')
    parents=[process_identity(os.getpid())]
    try:parent=process_identity(os.getppid())
    except OSError:parent=None
    if parent and Path(parent['image']).resolve()==runtime.parent/'MyLitleOPT.exe':parents.append(parent)
    for name in ('UpdateRunner.exe','runtime/update_cleanup.ps1'):
        if digest(checked_file(runtime.parent,name).read_bytes())!=receipt['files'][name]:
            raise ValueError('Update helper damaged; run Repair.cmd')
    folder=Path(tempfile.mkdtemp(prefix='MyLitleOPT-update-')).resolve();regular(folder)
    request=dict(schema=1,id=ID,game=str(game.parent),source=str(source),profile=str(profile.resolve()),
        build=marker['build'],version=marker['version'],previous_build=receipt.get('build'),
        parents=parents,args=list(args),language=game_language(profile),installer_sha256=manifest['files']['MyLitleOPT-Setup.exe'])
    names=['UpdateRunner.exe','setup.exe','cleanup.ps1','request.json','ready']
    started=False
    try:
        shutil.copyfile(runtime.parent/'UpdateRunner.exe',folder/names[0])
        shutil.copyfile(source/'MyLitleOPT-Setup.exe',folder/names[1])
        shutil.copyfile(runtime/'update_cleanup.ps1',folder/names[2])
        if digest((folder/'setup.exe').read_bytes())!=request['installer_sha256']:raise ValueError('Installer changed during handoff')
        atomic(folder/'request.json',json.dumps(request,ensure_ascii=False).encode())
        atomic(profile/'mylitleopt_update.json',json.dumps(dict(state='pending',version=marker['version'],build=marker['build']),ensure_ascii=False).encode())
        shell=Path(os.environ['SystemRoot'])/'System32/WindowsPowerShell/v1.0/powershell.exe'
        # Inline local script, like Install.cmd: do not change execution policy.
        # Encode only path data so quotes, Unicode and shell metacharacters stay data.
        path64=base64.b64encode(str(folder/'request.json').encode()).decode('ascii')
        script='& {\n'+(folder/'cleanup.ps1').read_text(encoding='utf-8')+'\n} -RequestFile ([Text.Encoding]::UTF8.GetString([Convert]::FromBase64String(\''+path64+'\')))'
        command=[str(shell),'-NoProfile','-NonInteractive','-Command',script]
        proc=subprocess.Popen(command,cwd=str(folder),creationflags=subprocess.CREATE_NO_WINDOW,
            stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,close_fds=True)
        started=True;deadline=time.monotonic()+15
        while not (folder/'ready').exists():
            if proc.poll() is not None or time.monotonic()>deadline:raise RuntimeError('Update helper did not start; run Install.cmd')
            time.sleep(.05)
        if (folder/'ready').read_text()!=marker['build']:raise ValueError('Unexpected update handoff')
        return dict(pid=proc.pid,folder=str(folder),build=marker['build'])
    except BaseException:
        if started:raise # the cleanup wrapper now owns these files
        # Only this newly created, resolved temporary child and our four files.
        assert folder.parent==Path(tempfile.gettempdir()).resolve() and folder.name.startswith('MyLitleOPT-update-')
        for name in names:(folder/name).unlink(missing_ok=True)
        if folder.exists():folder.rmdir()
        raise
