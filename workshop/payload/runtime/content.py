"""Build the active, read-only-to-the-game mod from the player's own files."""
import base64
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import tempfile

ID = 'MyLitleOPT.Stellaris.Windows'
MARK = 'mylitleopt.package.json'
JOURNAL = '.mylitleopt-descriptor-v1.json'
PATH_LINE = re.compile(rb'(?im)^([ \t]*path[ \t]*=[ \t]*)"[^"\r\n]*"')

def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def atomic(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, prefix='.mlo-', delete=False) as file:
        tmp = Path(file.name)
        try:
            file.write(data)
            file.flush()
            os.fsync(file.fileno())
        except BaseException:
            file.close()
            tmp.unlink(missing_ok=True)
            raise
    try:
        os.replace(tmp, path)
    finally:
        tmp.unlink(missing_ok=True)

def child(root, rel):
    part=Path(rel)
    if part.is_absolute() or part.drive or '..' in part.parts or not part.parts:
        raise ValueError('Invalid relative path: '+str(rel))
    candidate=(root/part).resolve()
    if not candidate.is_relative_to(root.resolve()): raise ValueError('Path outside package')
    return candidate

def descriptor(profile, rel):
    path=child(profile,rel)
    if path.parent!=(profile/'mod').resolve() or path.suffix.lower()!='.mod':
        raise ValueError('Unexpected descriptor: '+str(rel))
    return path

def enabled_package(profile):
    from ui_compat.selection import descriptor as info
    conf=profile/'dlc_load.json'
    if not conf.is_file(): return None
    found=[]
    for pos,rel in enumerate(read(conf).get('enabled_mods',[])):
        descriptor(profile,rel)
        try: row=info(profile,rel,pos)
        except FileNotFoundError: continue
        if not row['path']: continue
        marker=Path(row['path'])/MARK
        if marker.is_file() and read(marker).get('id')==ID:
            found.append((rel,read(marker)))
    if len(found)>1: raise ValueError('MyLitleOPT is enabled twice in the playset')
    return found[0] if found else None

def materialize(recipe, raw):
    if digest(raw)!=recipe['base']: raise ValueError('Changed original file: '+recipe['path'])
    lines=raw.replace(b'\r\n',b'\n').splitlines(keepends=True)
    pieces=[b''.join(lines[op[0]:op[0]+op[1]]) if isinstance(op,list) else op.encode('utf-8') for op in recipe['parts']]
    result=b''.join(pieces)
    if recipe['crlf']: result=result.replace(b'\n',b'\r\n')
    if digest(result)!=recipe['result']: raise ValueError('Reconstruction mismatch: '+recipe['path'])
    return result

def write_projection(runtime, game, dest, compatibility=None):
    if compatibility is not None and not compatibility.enabled('_core'):
        return
    for f in (runtime/'data').rglob('*'):
        if f.is_file():
            if compatibility is not None and not compatibility.data_allowed(f.relative_to(runtime/'data').as_posix()):continue
            target=dest/f.relative_to(runtime/'data')
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(f,target)
    for rule in read(runtime/'overrides.json'):
        if compatibility is not None and not compatibility.data_allowed(rule['path']):continue
        target=child(dest,rule['path'])
        target.parent.mkdir(parents=True,exist_ok=True)
        # The relative name has already passed the destination check. A Steam
        # library can legitimately mount read-only game assets on another volume.
        try: target.write_bytes(materialize(rule,(game/rule['path']).read_bytes()))
        except Exception as error:
            if compatibility is None:raise
            from compatibility import SegmentFailure
            raise SegmentFailure(compatibility.policy['content'][rule['path']],error) from error
    support=dest/'native/ui_compat'
    (support/'base').mkdir(parents=True)
    layout=dest/'interface/discoveries_view.gui'
    if layout.is_file():shutil.copyfile(layout,support/'base/discoveries_view.gui')
    else:(support/'base/discoveries_view.gui').write_bytes(b'')
    for name in ('proven_missing.json','giga44_sources.json','giga_sources.json','temporary_smo46_sources.json','temporary_acot46_sources.json','acot_localization_sources.json'):
        shutil.copyfile(runtime/'ui_compat'/name,support/name)

def recover(profile):
    journal=profile/JOURNAL
    if not journal.exists(): return
    row=read(journal)
    if row.get('id')!=ID: raise ValueError('Unknown descriptor journal')
    path=descriptor(profile,row['descriptor'])
    base=profile/'.mylitleopt-portable'
    dest=child(base,row['projection'])
    if dest.parent!=base.resolve() or not dest.name.startswith('run-'):
        raise ValueError('Invalid projection journal')
    if path.is_file() and digest(path.read_bytes())==row['temporary']:
        atomic(path,base64.b64decode(row['original'],validate=True))
    if dest.exists():
        marker=dest/'.mlopt-owned'
        if marker.is_file() and marker.read_text()==ID:
            # This tree was created privately for this run; do not follow any links.
            shutil.rmtree(dest)
    if base.exists() and not any(base.iterdir()): base.rmdir()
    journal.unlink()


def _write_outputs151(dest, outputs):
    # Only for a fresh, private projection. Manifest, active descriptor,
    # playset and journal stay on the main thread.
    def serial():
        for name,data in outputs.items():
            target=child(dest,name)
            if data is None: target.unlink(missing_ok=True)
            else: atomic(target,data)

    if not hasattr(os.path,'isreserved') or sum(data is not None for data in outputs.values()) < 16:
        return serial()
    try:
        from concurrent.futures import ThreadPoolExecutor
        from threading import Event
    except ImportError:
        return serial()

    # Check names and file-vs-directory collisions before scheduling.
    # Resolve on the caller before concurrent creation starts. On Windows,
    # creating missing parents concurrently with Path.resolve can raise.
    files=set()
    parents=set()
    jobs=[]
    for name,data in outputs.items():
        part=Path(name)
        target=dest/part
        if (part.drive or part.root or '..' in part.parts or not part.parts or
                target in files or target in parents or
                any(parent in files for parent in target.parents) or
                any(os.path.isreserved(item) for item in part.parts)):
            return serial()
        files.add(target)
        parents.update(target.parents)
        jobs.append((name,target,data))

    prepared=set()
    for name,target,data in jobs:
        if data is not None and target.parent not in prepared:
            if child(dest,name)!=target:
                return serial()
            target.parent.mkdir(parents=True,exist_ok=True)
            prepared.add(target.parent)

    ready=Event()
    released=False
    def store(group):
        ready.wait()
        if not released:
            return
        for name,target,data in group:
            if child(dest,name)!=target:
                raise ValueError('Projection path changed before publication')
            if data is None: target.unlink(missing_ok=True)
            else: atomic(target,data)

    try:
        pool=ThreadPoolExecutor(max_workers=4,thread_name_prefix='mlopt_output')
    except (ImportError,RuntimeError,OSError):
        return serial()
    with pool:
        try:
            tasks=[pool.submit(store,jobs[i::4]) for i in range(4)]
            released=True
        except (RuntimeError,OSError):
            pass
        finally:
            ready.set()
        if released:
            for task in tasks:
                task.result()
            return
    # A failed submission cannot have released a writer.
    return serial()


@contextmanager
def _base_projection150(profile,rel,runtime,game,compatibility=None):
    from ui_compat.selection import plan
    base=profile/'.mylitleopt-portable'
    if base.is_symlink() or base.is_junction(): raise ValueError('Linked projection directory')
    base.mkdir(exist_ok=True)
    dest=Path(tempfile.mkdtemp(prefix='run-',dir=base))
    (dest/'.mlopt-owned').write_text(ID)
    path=descriptor(profile,rel)
    original=path.read_bytes()
    quoted=b'"'+dest.as_posix().encode('utf-8')+b'"'
    temporary,count=PATH_LINE.subn(lambda m:m[1]+quoted,original)
    if count!=1:
        shutil.rmtree(dest)
        raise ValueError('Expected one directory path in the MyLitleOPT descriptor')
    record=dict(id=ID,game=str(game.resolve()),descriptor=rel,projection=dest.name,original=base64.b64encode(original).decode(),temporary=digest(temporary))
    atomic(profile/JOURNAL,json.dumps(record).encode())
    try:
        write_projection(runtime,game,dest,compatibility)
        if path.read_bytes()!=original: raise ValueError('Playset changed during launch')
        atomic(path,temporary)
        if compatibility is not None and not compatibility.enabled('_core'):
            outputs,info={},dict(adapters=[],warnings=['Native/content core unavailable; empty MyLitleOPT projection'])
        else:outputs,info=plan(profile,dest,game,compatibility=compatibility)
        _write_outputs151(dest,outputs)
        record['files']=[f.relative_to(dest).as_posix() for f in dest.rglob('*') if f.is_file()]
        atomic(profile/JOURNAL,json.dumps(record).encode())
        yield info
    finally:
        recover(profile)


# The optional module is reached only from a fully checked compatibility plan.
def _icons150(profile, rel, runtime, compat):
    from importlib.util import find_spec
    name = 'interface_lazy_icons'
    if compat is None or not compat.enabled(name):
        return None
    try:
        if not compat.enabled('_core') or compat.image_mode != 'exact':
            raise ValueError('Icons require an exact game image')
        policy = compat.policy
        node = policy['nodes'][name]
        if (node['kind'] != 'optional' or node['requires'] != ['_core'] or
                set(node['files']) != {'mlopt_icons150.py', 'optional/icon_recipes.json'}):
            raise ValueError('Unexpected icons contract')
        conf = read(profile/'dlc_load.json')
        if conf.get('enabled_mods') != [rel]:
            raise ValueError('Icons require MyLitleOPT alone')
        entry = enabled_package(profile)
        edition = read(runtime/'edition.json')
        if not entry or entry[0] != rel:
            raise ValueError('Missing active package marker')
        marker = entry[1]
        if (not re.fullmatch('[a-f0-9]{64}',compat.package_build) or
                compat.package_build != edition['build'] or compat.package_version != '165.3' or
                edition['version'] != compat.package_version or policy['baseline'] != compat.game_hash or
                edition['game_sha256'] != compat.game_hash or marker.get('id') != ID or
                any(marker.get(k) != edition[k] for k in ('build','version','game_sha256',
                                                           'compatibility_sha256','compatibility_schema')) or
                digest((runtime/'compatibility.json').read_bytes()) != edition['compatibility_sha256']):
            raise ValueError('Active release differs from icon contract')
        src = child(runtime,'mlopt_icons150.py')
        expected = node['files']['mlopt_icons150.py']
        recipe = 'optional/icon_recipes.json'
        if digest(child(runtime,recipe).read_bytes()) != node['files'][recipe]:
            raise ValueError('Icons recipe changed after preflight')
        if (src.parent != runtime.resolve() or src.name != 'mlopt_icons150.py' or
                digest(src.read_bytes()) != expected):
            raise ValueError('Icons module changed after preflight')
        spec = find_spec('mlopt_icons150')
        if (not spec or not spec.origin or Path(spec.origin).resolve() != src or
                (spec.cached and Path(spec.cached).exists())):
            raise ValueError('Unknown icons import path or bytecode cache')
        import mlopt_icons150
        if Path(mlopt_icons150.__file__).resolve() != src or digest(src.read_bytes()) != expected:
            raise ValueError('Icons module identity differs')
        return mlopt_icons150.projection
    except (OSError,ValueError,TypeError,KeyError,IndexError,AttributeError,ImportError,SyntaxError) as fault:
        compat.disable(name,str(fault))
        return None


@contextmanager
def _projection150(profile,rel,runtime,game,compatibility=None):
    layer = _icons150(profile,rel,runtime,compatibility) or _base_projection150
    with layer(profile,rel,runtime,game,compatibility) as info:
        yield info


# Embedded in content.py. No code is loaded from the optional data packs.
MINING151 = 'ai_mining151'
RETURN151 = 'mining_return151'
RULE151 = 'common/game_rules/00_rules.txt'
SCRIPTS151 = {f'common/{p}/mlopt151_mine.txt' for p in
    ('on_actions','scripted_triggers','scripted_effects','script_values','static_modifiers')} | {'events/mlopt151_mine.txt'}

def _assert151(ok, why):
    if not ok: raise ValueError(why)

def _gate151(profile,rel,runtime,plan):
    # Check before our descriptor is temporarily redirected. No examination of saves.
    if plan is None or not plan.enabled(RETURN151):return
    try:
        _assert151(plan.enabled('_core') and plan.image_mode=='exact' and plan.game_hash==plan.policy['baseline'],
                   'Orbital recovery needs an exact game image')
        ed=read(runtime/'edition.json')
        _assert151(plan.package_version==ed['version']=='165.3' and ed['build']==plan.package_build and
            plan.game_hash==ed['game_sha256'] and
            ed['compatibility_sha256']==digest((runtime/'compatibility.json').read_bytes()),'Orbital package mismatch')
        _assert151(read(profile/'dlc_load.json').get('enabled_mods')==[rel],'Single-mod mining trial only')
        entry=enabled_package(profile)
        _assert151(entry and entry[0]==rel and entry[1]['id']==ID and all(entry[1][k]==ed[k] for k in
            ('build','version','game_sha256','compatibility_sha256','compatibility_schema')),'Unknown active package')
        _assert151(plan.population_supported and plan.enabled('population_core'),'Player transition unavailable')
    except (ValueError,TypeError,OSError,KeyError,AttributeError) as fault:
        plan.disable(RETURN151,str(fault))

def _read151(runtime,game,plan,node):
    contract=plan.policy['nodes'][node]
    name='optional/'+node+'.json'
    _assert151(contract['kind']=='optional' and set(contract['files'])=={name} and
        all(plan.enabled(n) for n in contract['requires']),'Unverified mining dependencies')
    data=child(runtime,name).read_bytes()
    _assert151(digest(data)==contract['files'][name],'Mining data changed after preflight')
    pack=json.loads(data)
    _assert151(pack['segment']==node and pack['game']==plan.game_hash,'Mining data mismatch')
    for folder,want in pack['inventory'].items():
        _assert151(sorted(p.name for p in (game/folder).glob('*.txt'))==want,'Changed definitions in '+folder)
    out={k:v.encode('utf8') for k,v in pack['scripts'].items()}
    if node==MINING151:
        recipe=pack['rule']
        _assert151(recipe['path']==RULE151 and recipe['base']==contract['game_files'][RULE151],
            'Unknown mining rule source')
        out[RULE151]=materialize(recipe,child(game,RULE151).read_bytes())
        _assert151(set(out)==SCRIPTS151|{RULE151},'Incomplete automatic mining segment')
    else:
        _assert151(set(out)==SCRIPTS151-{'common/script_values/mlopt151_mine.txt'},'Incomplete station recovery')
        _assert151(not any(b'delete_fleet' in v or b'add_modifier' in v or b'mlopt151mine.10' in v
            for v in out.values()),'Recovery must never convert stations')
    _assert151({k:digest(v) for k,v in out.items()}==pack['output'],'Mining output differs from manifest')
    return out

def _add151(profile,rel,runtime,game,plan):
    from compatibility import SegmentFailure
    for node in (MINING151,RETURN151):
        if not plan.enabled(node):continue
        try:
            state=read(profile/JOURNAL)
            dest=child(profile/'.mylitleopt-portable',state['projection'])
            _assert151(state['id']==ID and state['descriptor']==rel and state['game']==str(game.resolve())
                and (dest/'.mlopt-owned').read_text()==ID,'Unknown temporary mod')
            out=_read151(runtime,game,plan,node)
            _assert151(not any(child(dest,k).exists() for k in out),'Mining target is already supplied')
        except (ValueError,TypeError,OSError,KeyError,IndexError,AttributeError) as fault:
            plan.disable(node,str(fault))
            continue
        try:
            for k,b in out.items():
                target=child(dest,k)
                target.parent.mkdir(parents=True,exist_ok=True)
                with target.open('xb') as f:
                    if f.write(b)!=len(b):raise OSError('Incomplete mining data')
                _assert151(target.read_bytes()==b,'Mining file changed during assembly')
            state['files'].extend(out)
            atomic(profile/JOURNAL,json.dumps(state).encode())
        except (ValueError,TypeError,OSError,KeyError) as fault:
            # The outer context discards this whole projection. No child has run.
            raise SegmentFailure(node,fault) from fault
        return dict(mode='opt_in' if node==MINING151 else 'return_only',files=len(out),node=node)
    return dict(mode='native',files=0)

@contextmanager
def projection(profile,rel,runtime,game,compatibility=None):
    if compatibility is None or RETURN151 not in compatibility.policy['nodes']:
        with _projection150(profile,rel,runtime,game,compatibility) as info:yield info
        return
    config=digest((profile/'dlc_load.json').read_bytes())
    compatibility.disable('ai_mining151','160 retains physical stations')
    _gate151(profile,rel,runtime,compatibility)
    with _projection150(profile,rel,runtime,game,compatibility) as info:
        note=_add151(profile,rel,runtime,game,compatibility)
        _assert151(digest((profile/'dlc_load.json').read_bytes())==config and
            digest(descriptor(profile,rel).read_bytes())==read(profile/JOURNAL)['temporary'],
            'Playset changed while creating the test projection')
        yield dict(info,mining151=note)
