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

def child(root, rel, *, boundary=None):
    part=Path(rel)
    if part.is_absolute() or part.drive or '..' in part.parts or not part.parts:
        raise ValueError('Invalid relative path: '+str(rel))
    candidate=(root/part).resolve()
    if not candidate.is_relative_to(root.resolve() if boundary is None else boundary): raise ValueError('Path outside package')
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
            if not chosen169(compatibility,f.relative_to(runtime/'data').as_posix()):continue
            target=dest/f.relative_to(runtime/'data')
            target.parent.mkdir(parents=True,exist_ok=True)
            key169=f.relative_to(runtime/'data').as_posix()
            target.write_bytes(project169(key169,f.read_bytes(),compatibility))
    for rule in read(runtime/'overrides.json'):
        if compatibility is not None and not compatibility.data_allowed(rule['path']):continue
        if not chosen169(compatibility,rule['path']):continue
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
        if compatibility is not None and compatibility.enabled("combined_and"):
            # Optional, local to M112. A missing helper does not disable the native path.
            from compatibility import SegmentFailure
            helper=runtime/'logic180.py'
            report180={'status':'missing or changed helper'}
            try:
                if helper.resolve()==helper and helper.is_file() and helper.stat().st_size<262144 and digest(helper.read_bytes())=='9d1b22c63789281412a782fae82d0b5356baee907eedce99bee0ceda8cb60916':
                    import logic180
                    if Path(logic180.__file__).resolve()!=helper or digest(helper.read_bytes())!='9d1b22c63789281412a782fae82d0b5356baee907eedce99bee0ceda8cb60916':
                        raise ValueError('M112 projection source changed during preflight')
                    report180=logic180.apply180(profile,dest,game,compatibility)
                info=dict(info,logic180=report180)
            except Exception as fault:
                # Any writes belong to this temporary projection, which is discarded.
                raise SegmentFailure('combined_and',fault) from fault
        if compatibility is not None and compatibility.enabled("scripts172"):
            from compatibility import SegmentFailure
            try:
                from scripts172 import apply172
                done=apply172(profile,dest,game,compatibility)
                if not done:compatibility.disable("scripts172","No eligible base event chains")
                info=dict(info,batches172=done)
            except Exception as fault:
                raise SegmentFailure("scripts172",fault) from fault
        if compatibility is not None:
            from compatibility import SegmentFailure
            results={}
            for name in ('paragon174','shroud174'):
                if not compatibility.enabled(name):continue
                try:
                    from event_context174 import guard
                    results[name]=guard(profile,dest,game,name,compatibility)
                    if results[name]!='applied':compatibility.disable(name,results[name])
                except Exception as fault:
                    raise SegmentFailure(name,fault) from fault
            if results:info=dict(info,context174=results)
        if compatibility is not None and compatibility.enabled('living_standard1741'):
            from compatibility import SegmentFailure
            try:
                from living_standard1741 import guard as guard_standard
                status = guard_standard(profile, dest, game, compatibility)
                if status != 'applied':
                    compatibility.disable('living_standard1741', status)
                info = dict(info, living_standard1741=status)
            except Exception as fault:
                raise SegmentFailure('living_standard1741', fault) from fault
        if compatibility is not None and compatibility.enabled('ai_deficit175'):
            from compatibility import SegmentFailure
            try:
                from ai_deficit175 import guard as guard_deficit
                status = guard_deficit(profile, dest, game, compatibility)
                if status != 'applied':
                    compatibility.disable('ai_deficit175', status)
                info = dict(info, ai_deficit175=status)
            except Exception as fault:
                raise SegmentFailure('ai_deficit175', fault) from fault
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
        if not compat.enabled('_core') or not compat.build178(compat.policy['baseline']):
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
                compat.package_build != edition['build'] or compat.package_version != '183.0' or
                edition['version'] != compat.package_version or policy['baseline'] != edition['game_sha256'] or
                not compat.build178(edition['game_sha256']) or marker.get('id') != ID or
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
        _assert151(plan.enabled('_core') and plan.build178(plan.policy['baseline']),
                   'Orbital recovery needs a verified game image')
        ed=read(runtime/'edition.json')
        _assert151(plan.package_version==ed['version']=='183.0' and ed['build']==plan.package_build and
            plan.build178(ed['game_sha256']) and
            ed['compatibility_sha256']==digest((runtime/'compatibility.json').read_bytes()),'Orbital package mismatch')
        _assert151(getattr(plan,'recovery166',False),'Station recovery requires verified providers')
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
    # Old campaign recovery uses the same scripts. No exception for station removal.
    _assert151(pack['segment']==node and (plan.build178(pack['game']) if node==RETURN151 else
               (plan.image_mode=='exact' and pack['game']==plan.game_hash)),'Mining data mismatch')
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
    from ui_compat.selection import inventory_session177
    with inventory_session177() as finish_inventory, _projection150(profile,rel,runtime,game,compatibility) as info:
        note=_add151(profile,rel,runtime,game,compatibility)
        _assert151(digest((profile/'dlc_load.json').read_bytes())==config and
            digest(descriptor(profile,rel).read_bytes())==read(profile/JOURNAL)['temporary'],
            'Playset changed while creating the test projection')
        info=dict(info,mining151=note)
        if compatibility.enabled('settings167'):
            try:
                from settings167 import project
                info['settings167']=project(profile,rel,runtime,game,compatibility)
            except (OSError,ImportError,SyntaxError,KeyError,TypeError,ValueError,AttributeError,IndexError) as fault:
                compatibility.disable('settings167',str(fault))
        finish_inventory()
        yield info


# Included in the sealed content module. Only startup and the local settings editor read this.
PREF166 = 'mylitleopt_playset.json'
CHOICES166 = tuple('ai_orders153 ai_decisions153 fleet_empty154 job_projection156 production160 science1601 designation1601 ministers162 station163 event1631 evade164 atlas164 access1642 orders1642 links165 cooldowns165 arrival165 deadlines1651 regen1652'.split())

def unique166(items):
    result = {}
    for key, value in items:
        if key in result:
            raise ValueError('Duplicate key in MyLitleOPT preferences')
        result[key] = value
    return result

def preferences166(profile):
    import stat
    path = profile/PREF166
    try:
        info = path.lstat()
    except FileNotFoundError:
        return preset_preferences169(DEFAULT_PRESET169)
    if (not stat.S_ISREG(info.st_mode) or info.st_size>2048 or info.st_nlink!=1 or
            getattr(info,'st_file_attributes',0)&stat.FILE_ATTRIBUTE_REPARSE_POINT):
        raise ValueError('Unsafe MyLitleOPT preferences')
    with path.open('rb') as f:
        raw = f.read(2049)
    if len(raw)>2048: raise ValueError('Oversized MyLitleOPT preferences')
    obj = json.loads(raw.decode('utf-8-sig'),object_pairs_hook=unique166)
    if (type(obj)!=dict or set(obj)-{'schema','allow_other_mods','disabled','preset','offline','month173','deficit175'} or obj.get('preset','hard') not in PRESETS169 or
            type(obj.get('schema'))!=int or obj['schema']!=1 or type(obj.get('allow_other_mods'))!=bool):
        raise ValueError('Invalid MyLitleOPT preferences')
    # Earlier writers omitted the name for an explicitly saved Hard selection.
    obj.setdefault('preset','hard')
    selected=offline169(obj)
    if obj.get('month173',True) is not True:raise ValueError('Invalid month options')
    if 'offline' in obj and obj['preset']!='hard' and not obj.get('month173') and not any(146<=i<=154 for i in selected):
        # Old explicit exclusions do not know the new Hard-only rows.
        obj['offline']=sorted(set(selected)|set(range(146,155)))
    if obj.get('deficit175',True) is not True:raise ValueError('Invalid deficit options')
    if 'offline' in obj and obj.get('preset')=='light' and not obj.get('deficit175'):
        obj['offline']=sorted(set(obj['offline'])|{155})
    off = obj.setdefault('disabled',[])
    if type(off)!=list or any(n not in (*CHOICES166,'economy138','input135','vision136') for n in off) or len(set(off))!=len(off):
        raise ValueError('Unknown or repeated MyLitleOPT option')
    return obj

def inspect166(profile,rel,game,plan):
    # The active descriptor points to our temporary directory on the final pass.
    # Its identity and bytes are independently checked by enabled_package and projection.
    from ui_compat.selection import provider183,root183,mod_tag183
    from ui_compat.script import Block,Document
    raw=(profile/'dlc_load.json').read_bytes()
    mods=json.loads(raw.decode('utf-8-sig'),object_pairs_hook=unique166)['enabled_mods']
    if (type(mods)!=list or any(type(n)!=str for n in mods) or mods.count(rel)!=1 or
            len({n.replace('\\','/').casefold() for n in mods})!=len(mods)):
        raise ValueError('Ambiguous MyLitleOPT playset')
    paths=set()
    stamp=[digest(raw)]
    risks=set()
    layers=[(game,set())]
    mine=SCRIPTS151-{'common/script_values/mlopt151_mine.txt'}
    pop_conflicts=[]
    providers=[]
    pop={k for k,v in plan.policy['content'].items() if v=='scripts_population' and not k.startswith('localisation/')}
    for i,n in enumerate(mods):
        if n==rel: continue
        desc=descriptor(profile,n)
        seen=[]
        row=provider183(profile,n,i,seen)
        path,data=seen[0]
        if path!=desc or (data is not None and desc.read_bytes()!=data):
            raise ValueError('Descriptor changed during inspection')
        root=root183(row)
        tag=mod_tag183(n,i)
        if row['opaque']:
            status=row.get('issue183','zip')
            providers.append((i+1,tag,status))
            stamp.append((status,getattr(root,'stamp',None)))
        stamp.append(digest(data) if data is not None else None)
        if root is None:
            # Unknown content can replace save and UI data. It cannot change
            # the already verified native ABI of independent optimizations.
            risks.update(('scripts_population','production160','mining_return151',
                          'settings167','content_vivarium'))
            continue
        if root in paths or not root.is_dir():
            raise ValueError('Duplicate or missing mod directory')
        paths.add(root)
        doc=Document(data.decode('utf-8-sig'))
        replacements=set()
        for key,a,b in Block(doc,-1,len(doc.tokens)).properties():
            if key.casefold()!='replace_path': continue
            if a!=b: raise ValueError('Invalid replace_path')
            v=doc.tokens[a].value.strip('"').replace('\\','/').strip('/').casefold()
            if not v or '..' in v.split('/'): raise ValueError('Ambiguous replace_path')
            replacements.add(Path(v).as_posix().casefold())
        def shadows(name):
            return any(v=='.' or name.casefold()==v or name.casefold().startswith(v+'/') for v in replacements)
        def supplied(name):
            return shadows(name) or (root/name).exists()
        if any(supplied(k) for k in mine): risks.add('mining_return151')
        # Record only a load-order number, numeric Workshop ID and our own
        # resource key. Never copy a path or free text from another descriptor.
        for k in sorted(pop):
            if not supplied(k):
                continue
            risks.add('scripts_population')
            kind='replace_path' if shadows(k) else 'file'
            pop_conflicts.append('('+tag+') '+kind+' '+k)
            break
        layers.append((root,replacements))
    try:
        catalog,names=catalog167(layers)
        stamp.append(catalog)
    except (OSError,ValueError,TypeError,KeyError,AttributeError,RuntimeError,IndexError):
        names=()
        risks.add('production160')
    return (tuple(stamp),tuple(sorted(risks)),len(mods),names,tuple(pop_conflicts),tuple(providers))

def configure166(profile,rel,game,plan):
    plan.eligible168=False
    plan.profile166=False
    plan.recovery166=False
    plan.snapshot166=None
    plan.options166=dict(status='unchecked')
    if not plan.enabled('_core'): return
    try:
        snap=inspect166(profile,rel,game,plan)
    except (OSError,ValueError,TypeError,KeyError,AttributeError,RuntimeError,IndexError) as error:
        configure169(plan,{'preset':'light'})
        plan.options166=dict(status='unverified',off169=list(EXTRA169))
        for n in (*CHOICES166,RETURN151): plan.disable(n,'Playset verification: '+str(error))
        return
    plan.snapshot166=snap
    providers=[dict(position=i,tag=tag,status=status) for i,tag,status in snap[5]] if len(snap)>5 else []
    unknown=[p for p in providers if p['status']!='zip']
    plan.recovery166=not unknown
    reasons={'production160':'Incomplete or ambiguous strategic resource catalogue, monthly production retained',
             'mining_return151':'Station recovery script conflict',
             'scripts_population':'Population recovery script conflict '+' | '.join(snap[4])}
    if unknown:
        note='Unverified mod provider ('+unknown[0]['tag']+') '+unknown[0]['status']
        for node in ('scripts_population','production160','mining_return151','settings167','content_vivarium'):
            reasons[node]=note
        # Record the primary cause before the dependency closure is evaluated.
        plan.disable('scripts_population',note)
    for n in snap[1]: plan.disable(n,reasons[n])
    try:
        prefs=preferences166(profile)
    except (ValueError,OSError,RecursionError) as error:
        configure169(plan,{'preset':'light'})
        plan.options166=dict(status='invalid',mods=snap[2],off169=list(EXTRA169))
        if providers:plan.options166['providers183']=providers
        for n in CHOICES166: plan.disable(n,PREF166+': '+str(error))
        return
    configure169(plan,prefs)
    plan.eligible168=True
    plan.options166=dict(status='checked',preset=plan.preset169,mods=snap[2],allow_other_mods=prefs['allow_other_mods'],
                         disabled=[k for k in prefs['disabled'] if k in CHOICES166],
                         off169=[k for k in prefs['disabled'] if k not in CHOICES166],conflicts=list(snap[1]),resources=len(snap[3]))
    if providers:plan.options166['providers183']=providers
    choose168(plan)

def choose168(plan):
    """Retain native eligibility separately from logical activation.
    Never revive a preflight refusal, quarantine, dependency or legacy veto.
    No UI available means that the old physical opt-out still applies."""
    if not getattr(plan,'eligible168',False):return
    opt=plan.options166
    mixed=opt['mods']>1 and not opt['allow_other_mods']
    stage=plan.enabled('settings167') and (plan.image_mode=='exact' or (plan.image_mode=='reviewed' and plan.build178(plan.policy['baseline'])))
    plan.profile166=bool(not mixed or stage)
    off=set(CHOICES166 if mixed else opt['disabled'])
    if 'station163' in off:off.add('atlas164')
    if not stage:
        for name in sorted(off):plan.disable(name,'Disabled by '+PREF166)
    opt['prepared_only']=sorted(n for n in off if plan.enabled(n))
    opt['active_at_start']=sorted(n for n in CHOICES166 if plan.enabled(n) and n not in off)
    opt['live_switches']=stage


def stable166(profile,rel,game,plan):
    if getattr(plan,'snapshot166',None) is not None and inspect166(profile,rel,game,plan)!=plan.snapshot166:
        raise ValueError('The selected mods changed during startup. Relaunch to check the new playset.')


# Preflight the effective overlay, never use file order as a numeric ID.
# The engine registry is authoritative at runtime.
REQUIRED167=frozenset(['energy', 'minerals', 'food', 'consumer_goods', 'alloys', 'volatile_motes', 'exotic_gases', 'rare_crystals', 'sr_living_metal', 'sr_zro', 'sr_dark_matter', 'nanites', 'unity'])
DIR167='common/strategic_resources'
def catalog167(layers):
    from ui_compat.script import Block,Document
    files={}
    for root,replacements in layers:
        if any(v=='.' or v==DIR167 or DIR167.startswith(v+'/') for v in replacements):
            files.clear()
        if any(v.startswith(DIR167+'/') for v in replacements):
            raise ValueError('Ambiguous resource overlay')
        folder=root/DIR167
        if not folder.exists():continue
        if not folder.is_dir() or folder.is_symlink() or folder.is_junction():
            raise ValueError('Unreadable resource overlay')
        layer=set()
        for path in folder.iterdir():
            if path.is_dir() or path.is_symlink() or path.is_junction():
                raise ValueError('Nested or linked resource overlay')
            if path.suffix.casefold()!='.txt':continue
            key=path.name.casefold()
            if key in layer or len(files)>4096:raise ValueError('Ambiguous file')
            files[key]=path
            layer.add(key)
    signatures=[]
    names=set()
    size=0
    for name,p in sorted(files.items()):
        size+=p.stat().st_size
        if size>16*1024*1024:raise ValueError('Resource catalogue too large')
        raw=p.read_bytes()
        signatures.append((name,digest(raw)))
        doc=Document(raw.decode('utf-8-sig'))
        for k,a,b in Block(doc,-1,len(doc.tokens)).properties():
            if a==b and k.startswith('@'):continue
            k=k.strip('"')
            if k.startswith('@') or k=='inline_script' or a==b or k in names:
                raise ValueError('Ambiguous resource '+k)
            names.add(k)
    if not REQUIRED167<=names or len(names)>4096:raise ValueError('Incomplete resource catalogue')
    return tuple(signatures),tuple(sorted(names))


# Stable public selection IDs. Never accept DLL names, paths, or code from a profile.
PRESETS169=('light','standard','hard')
DEFAULT_PRESET169='standard'
EXTRA169=('economy138','input135','vision136')
LIVE169=(*range(1,20),36,88,71)
# One vote per atomic unit. The other members are displayed in their own rows.
PAIRS169={21:20,22:20,69:20}
PROTECTED169=(23,24,121,127,131,132,133,140,141)
START169=tuple(i for i in range(20,156) if i not in (44,*LIVE169,*PAIRS169,*PROTECTED169))
REQUIRES169={146: 36, 147: 104, 148: 55, 149: 116, 150: 143, 151: 2, 152: 49, 153: 144, 154: 28,12:9,37:36,38:36,39:36}
OWNERS169={
 146: 'month173_economy', 147: 'month173_network', 148: 'month173_targets', 149: 'month173_indices', 150: 'month173_effects', 151: 'month173_decisions', 152: 'month173_country', 153: 'month173_ships', 154: 'month173_matrix',
 142:"flagscan172",143:"expiry172",144:"shipload172",145:"scripts172",
 26:'population_quarter',31:'job_system_sources',
 155:'ai_deficit175',44:'content_expansion',45:'content_habitats',49:'country_modifiers',
 92:'ui_tree',93:'ui_layout',94:'fleet_icon_ui',95:'map_visibility',96:'map_updates',
 97:'archive_ui',98:'exhibit_rule',99:'vivarium_ui',100:'content_vivarium',101:'psionic_ui',
 102:'content_particles',103:'sector_bfs',104:'relay_network',105:'relay_budget',
 108:'aura_schedule',109:'storm_schedule',110:'access_cache',
 111:'discarded_ship_list',112:'combined_and',113:'system_membership',114:'secondary_membership',
 120:'worker_wait',128:'filelist_collection',129:'startup_index143',130:'interface_lazy_icons',
 134:'temporary_acot142',135:'legacy_technology150',136:'legacy_sbtg150',137:'legacy_bpvr150',
 138:'legacy_bts150',139:'legacy_text150'}
# The sequence is part of each private startup ABI.
FIELDS169={'community_diplomacy':(50,51,59,61,62,72,76,79,81,85,37,38,39),
           'ai_reuse':(40,41,42,43), 'combat_core':(66,67,68), 'ui_common':(89,90),'population_reuse':(27,)}
SCRIPT169={'scripts_assimilation':33,'scripts_fauna':107}
def chosen169(plan,path):
    if plan is None:return True
    owner=plan.policy['content'].get(path)
    return SCRIPT169.get(owner) not in getattr(plan,'omit169',())
SHARED169={
 'assignment_incremental':(30,32),'machine_automod':(32,), 'fauna_schedule':(106,),
 'community_diplomacy':(61,73,74,77,78,81,82,83,84,86,87),
 'route_core':(52,53,54),'population_core':(28,29),'population_reuse':(27,),
 'country_calendar':(48,), 'ai_reuse':(55,56),'combat_core':(65,), 'ui_common':(91,),
 'modifier_numeric':(115,116,117,118,119),'biogenesis_growth':(60,)}
UISELECT169={'focus':70,'giga44':124,'standalone':125,'music':125,'resources':125,
             'smo46':126,'acot142':134,'acot46':134,'acot_localization':134}
DEFINE169={34:'POP_GROUP_COLLAPSING_THRESHOLD',35:'POP_ETHOS_DIVERGENCE_INTERVAL',
 46:'AI_MIN_HABITABILITY_TO_COLONIZE',47:'TRIGGERED_MODIFIER_UPDATE_DELAY',
 63:'NAVAL_CAPACITY_MULT_DEFAULT',64:'AUTOMATE_FLEET_SEARCH_COOLDOWN_DAYS',75:'DIPLOMACY_WEIGHT_NAVAL_FACTOR'}
def preset_mask169(name):
    if name not in PRESETS169:raise ValueError('Unknown MyLitleOPT preset')
    if name=='light':return 1|8|16
    if name=='standard':return 0x3fffff&~(32|2048|1048576)
    return 0x7fffff
def preset_preferences169(name):
    mask=preset_mask169(name)
    return dict(schema=1,allow_other_mods=bool(mask&1),preset=name,
                disabled=[key for i,key in enumerate((*CHOICES166,*EXTRA169),1) if not mask&(1<<i)])
def default169(name):
    if name=='standard':return [32,41,42,43,50,51,53,57,58,59,60,62,63,66,67,68,75,79,80,*range(146,155)]
    if name=='light':
        keep={27,28,29,30,31,52,65,73,87,91,92,93,94,95,96,97,98,101,103,104,105,
              *range(110,118),119,120,128,129,142,143}
        return [i for i in START169 if i not in keep]
    if name!='hard':raise ValueError('Unknown MyLitleOPT preset')
    return []
def offline169(obj):
    ids=obj.get('offline',default169(obj.get('preset','hard')))
    if (type(ids)!=list or len(ids)>len(START169)+1 or
        any(type(i)!=int or (i!=44 and i not in START169) for i in ids) or ids!=sorted(set(ids))):
        raise ValueError('Invalid MyLitleOPT startup options')
    # Legacy admission and the limit both had to be on for an effective limit.
    return tuple(sorted({45 if i==44 else i for i in ids}))
def expand169(ids):
    out=set(ids)
    if 44 in out or 45 in out:out.update((44,45))
    out.update(k for k,v in PAIRS169.items() if v in out)
    out.update(k for k,v in REQUIRES169.items() if v in out)
    return out
def disabled169(policy,profile,ids=None):
    nodes=policy['nodes']
    off=expand169(default169(profile) if ids is None else ids)
    blocked={node for i,node in OWNERS169.items() if i in off}
    if not blocked<=set(nodes):raise ValueError('Unknown startup dependency')
    while True:
        old=len(blocked)
        blocked.update(k for k,v in nodes.items() if set(v['requires'])&blocked)
        if old==len(blocked):break
    if blocked-set(OWNERS169.values()):
        raise ValueError('Undeclared owner dependency')
    return blocked
def configure169(plan,prefs):
    key=prefs['preset']
    ids=offline169(prefs)
    plan.preset169=key
    plan.start169=ids
    plan.omit169=frozenset(expand169(ids))
    for node in sorted(disabled169(plan.policy,key,ids)):
        plan.disable(node,'MyLitleOPT startup choice')
def pick169(name,cfg,plan):
    off=getattr(plan,'omit169',())
    # The trait schedule spans two entry sets. Disabling either provider
    # restores BOTH trait paths while preserving the six ordinary lookups.
    if name in ('assignment_incremental','machine_automod') and not (
            plan and plan.enabled('assignment_incremental') and plan.enabled('machine_automod')):
        off=set(off)|{32}
    # Without the census producer, faction membership must run natively.
    if name in ('population_schedule','community_diplomacy') and not (plan and plan.enabled('scripts_ideologies')):
        off=set(off)|{81}
    if name=='combat_core' and ((66 in off)!=(67 in off)):
        # Fleet kind/flags are the exact-build schema also used by station163.
        # Fail closed for an unrecognised layout. Ground and snapshots survive.
        if not plan.build178('acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38'):
            off=set(off)|{66,67}
    if name in FIELDS169:
        cfg['mask169']=sum(1<<j for j,i in enumerate(FIELDS169[name]) if i in off)
    if name in SHARED169:
        cfg['omit169']=[i for i in SHARED169[name] if i in off]
    if name=='population_schedule':
        cfg['ordinary169']=25 in off
        cfg['politics169']=79 in off or 81 in off
    if name=='community_diplomacy':
        cfg['ordinary169']=bool(79 in off)
        cfg['found169']=80 not in off
def project169(path,raw,plan):
    # Only signed, built-in MyLitleOPT sources in the ephemeral projection.
    off=getattr(plan,'omit169',())
    if not off:return raw
    import re
    from compatibility import SegmentFailure
    files={'common/scripted_effects/mlopt122_economy.txt':'scripts_population',
           'events/mlopt121_fleets.txt':'scripts_fleets','events/mlopt127_growth.txt':'scripts_fleets',
           'events/mlopt129_civilian.txt':'scripts_civilian','events/mlopt130_ideologies.txt':'scripts_ideologies'}
    owner='content_defines' if path.startswith('common/defines/') else files.get(path)
    if not owner:return raw
    if digest(raw)!=plan.policy['nodes'][owner]['files'].get('data/'+path):
        raise SegmentFailure(owner,'Unexpected projected input')
    def require(ok):
        if not ok:raise SegmentFailure(owner,'Startup option source drift')
    def once(a,b):
        nonlocal raw
        require(raw.count(a)==1)
        raw=raw.replace(a,b)
    def pulse_off(event):
        marker=rb'\bid = '+re.escape(event)+rb'\s+hide_window = yes\s+is_triggered_only = yes\s+trigger = \{'
        match=re.findall(marker,raw)
        require(len(match)==1)
        once(match[0],match[0]+b' always = no')
    # Preserve IDs in old queues. Suppress dormant clocks and random draws
    # without deleting a recovery trigger or changing a game definition.
    if path=='events/mlopt129_civilian.txt' and {42,43}<=set(off):
        pulse_off(b'mlopt129_civilian.1')
    if path=='events/mlopt121_fleets.txt' and {57,58,59,60}<=set(off):
        for i in (1,2,3):pulse_off(b'mlopt121.%d'%i)
    if path=='events/mlopt127_growth.txt':
        if 59 in off:pulse_off(b'mlopt127.3')
        if 60 in off:
            for i in (1,2):pulse_off(b'mlopt127.%d'%i)
    if owner=='scripts_ideologies' and 81 in off:
        for i in (3,4):pulse_off(b'mlopt130.%d'%i)
        if 80 in off:
            for i in (1,2):pulse_off(b'mlopt130.%d'%i)
        a=raw.find(b'  random_country = {')
        z=raw.find(b'\n  }\n }\n}',a)
        require(0<a<z and b'country_event = { id = mlopt130.4 days = 1 }' in raw[a:z])
        raw=raw[:a]+raw[z+4:]
    if owner=='content_defines':
        for i,k in DEFINE169.items():
            token=k.encode()
            if i in off and token in raw:
                raw,n=re.subn(rb'\b'+token+rb'[ \t]*=[ \t]*[.0-9]+',b'',raw)
                require(n==1)
    if owner=='scripts_population' and 20 in off:
        once(b'mlopt122_capture = yes',b'if = { limit = { always = no } mlopt122_capture = yes }')
    if path=='events/mlopt121_fleets.txt':
        if 57 in off:
            a=raw.find(b'  export_trigger_value_to_variable')
            z=raw.find(b'  country_event = { id = mlopt121.3 days = 3 }')
            require(0<a<z and raw[a:z].count(b'merge_fleet =')==1)
            raw=raw[:a]+b'  every_owned_fleet = { remove_fleet_flag = mlopt121_pool }\n'+raw[z:]
        if 58 in off:
            require(raw.count(b'mlopt121_compress = yes')==2)
            raw=raw.replace(b'mlopt121_compress = yes',b'remove_fleet_flag = mlopt121_destination_pending')
        if 59 in off:
            once(b'  change_variable = { which = mlopt127_refit_command value = 1 }',b'')
    if path=='events/mlopt127_growth.txt':
        if 59 in off:once(b'  change_variable = { which = mlopt127_refit_command value = 2 }',b'')
        if 60 in off:
            for n in (5,8):once(b'set_variable = { which = mlopt127_growth_command value = %d }'%n,b'clear_variable = mlopt127_growth_command')
    if owner=='scripts_ideologies':
        if 80 in off:
            a=raw.find(b'  if = {',raw.find(b'which = mlopt130_enabled'))
            z=raw.find(b'\n }\n}',a)
            require(0<a<z and b'mlopt130_found_ideology' in raw[a:z])
            raw=raw[:a]+raw[z:]
        if 81 in off:
            once(b'set_variable = { which = mlopt130_enabled value = 1 }',b'clear_variable = mlopt130_enabled')
            once(b'  change_variable = { which = mlopt130_annual_command value = 1 }',b'')
    return raw
