"""Read enabled descriptors and build an override plan without touching sources."""
import hashlib, json, re
from contextlib import contextmanager
from contextvars import ContextVar
from pathlib import Path
from . import root183
from .adapters import MODS, detect, build_layout, trim_resources
from .script import Block, Document
from .fallbacks import OWNED, standalone_plan
from .music_strip import GFX as MUSIC_GFX, TEXTURE as MUSIC_TEXTURE, corrected

LAYOUT='interface/discoveries_view.gui'
RESOURCE_FILES=(
 'interface/resource_groups/伞MUI_topbar_other_resource_groups.txt',
 'interface/resource_groups/伞MUI_tb_groups.txt',
)
from .focus_monthly import OUTPUTS as FOCUS_OUTPUTS, plan_focus
from .giga44 import OUTPUTS as GIGA44_OUTPUTS, plan_giga44
from .giga_optimization import OUTPUTS as GIGA_OUTPUTS, plan_giga
from .optimization_dependencies import require_framework
from .temporary_smo46 import OUTPUTS as OPT_OUTPUTS, plan_smo46
from .temporary_acot46 import OUTPUTS as ACOT_OUTPUTS, plan_acot46
from .acot_localization import OUTPUTS as ACOT_LOC_OUTPUTS, plan_acot_localization
# Output ownership is needed before the generator passes compatibility preflight.
CYBER_OUTPUTS=('events/machine_age_situation_events_1.txt',
               'events/origin_events_machine_age.txt',
               'common/scripted_effects/02_machine_age_effects.txt')
MANAGED=(*CYBER_OUTPUTS,LAYOUT,*RESOURCE_FILES,*OWNED,MUSIC_GFX,*FOCUS_OUTPUTS,*GIGA44_OUTPUTS,*GIGA_OUTPUTS,*OPT_OUTPUTS,*ACOT_OUTPUTS,*ACOT_LOC_OUTPUTS)

def digest(data):return hashlib.sha256(data).hexdigest()
def read_json(path):return json.loads(path.read_text(encoding='utf-8-sig'))

ARCHIVE_SHA183='13f198748d01ed89397b990d0314933666e69cf0efa47a30eb255150df643dd1'

def _archive183(path):
    # Optional reader. Do not execute a modified helper, and never make
    # directory playsets depend on its presence.
    helper=Path(__file__).with_name('archive183.py')
    if helper.resolve()!=helper or helper.stat().st_size>65536 or digest(helper.read_bytes())!=ARCHIVE_SHA183:
        raise ValueError('ZIP reader unavailable')
    import importlib.util
    spec=importlib.util.find_spec(__package__+'.archive183')
    if not spec or Path(spec.origin).resolve()!=helper or (spec.cached and Path(spec.cached).exists()):
        raise ValueError('Unknown ZIP reader')
    from . import archive183
    if Path(archive183.__file__).resolve()!=helper or digest(helper.read_bytes())!=ARCHIVE_SHA183:
        raise ValueError('ZIP reader changed')
    return archive183.open_root(path)

def mod_tag183(relative,order):
    ugc=re.fullmatch(r'mod/ugc_([0-9]{1,20})\.mod',relative.replace('\\','/'),re.I)
    return '#'+str(order+1)+(', Workshop '+ugc[1] if ugc else '')

def descriptor(profile,relative,order,*,_stamp=None):
    path=(profile/relative).resolve()
    if not path.is_relative_to((profile/'mod').resolve()) or path.suffix!='.mod':
        raise ValueError('Unsupported mod descriptor path')
    raw=path.read_bytes()
    if _stamp is not None:_stamp.append((path,raw))
    document=Document(raw.decode('utf-8-sig'))
    root=Block(document,-1,len(document.tokens))
    folder=root.scalar('path')
    archive=root.scalar('archive')
    return dict(id=root.scalar('remote_file_id'),name=root.scalar('name'),order=order,
                version=root.scalar('version'),supported_version=root.scalar('supported_version'),
                path=str((profile / folder).resolve()) if folder else None,
                archive183=archive,opaque=bool(archive) or not folder,descriptor=relative)

def provider183(profile,relative,order,stamp):
    """Build a local-only view. Unknown sources are never empty directories."""
    try:
        row=descriptor(profile,relative,order,_stamp=stamp)
    except FileNotFoundError:
        stamp.append(((profile/relative).resolve(),None))
        return dict(id=None,name=None,order=order,version=None,supported_version=None,
                    path=None,opaque=True,descriptor=relative,issue183='missing_descriptor')
    archive=row.pop('archive183')
    folder=Path(row['path']) if row['path'] else None
    if not archive and folder and folder.is_dir():return row
    row.update(opaque=True,path=None)
    if not (archive or folder):
        row['issue183']='missing_path'
        return row
    if not archive and folder.suffix.casefold()!='.zip':
        row['issue183']='missing_directory'
        return row
    try:
        # Two different providers cannot be interpreted as a single layer.
        source=profile/archive if archive else folder
        if (source.drive.startswith('\\') or '..' in source.parts or
                not source.is_absolute() or source.resolve()!=source or
                (folder and folder!=source)):
            row['issue183']='ambiguous_archive'
            return row
        tree=_archive183(source)
        internal=tree/'descriptor.mod'
        if internal.exists():
            if internal.stat().st_size>262144:raise ValueError('Oversize ZIP descriptor')
            document=Document(internal.read_text('utf-8-sig'))
            header=Block(document,-1,len(document.tokens))
            owner=header.scalar('remote_file_id')
            if owner and row.get('id') and owner!=row['id']:
                row['issue183']='archive_identity_mismatch'
                return row
            # Never silently ignore replacement directives that were not
            # visible to the ordinary launcher-descriptor checks.
            if any(k.casefold()=='replace_path' for k,_,_ in header.properties()):
                outer=Document(stamp[-1][1].decode('utf-8-sig'))
                def replacements(block):
                    result=set()
                    for k,a,b in block.properties():
                        if k.casefold()!='replace_path':continue
                        if a!=b:raise ValueError('Malformed replacement')
                        result.add(block.document.tokens[a].value.strip('"').replace('\\','/').strip('/').casefold())
                    return result
                if not replacements(header)<=replacements(Block(outer,-1,len(outer.tokens))):
                    row['issue183']='archive_replacement_mismatch'
                    return row
        row['zip183']=tree
    except (OSError,ValueError,RuntimeError,ImportError,SyntaxError,AttributeError):
        row['issue183']='unreadable_archive'
    return row

def _inventory177(profile,mod):
    raw=(profile/'dlc_load.json').read_bytes()
    config=json.loads(raw.decode('utf-8-sig'))
    stamp=[raw]
    rows=[provider183(profile,item,index,stamp) for index,item in enumerate(config.get('enabled_mods',[]))]
    dest=mod.resolve()
    ours=[index for index,r in enumerate(rows) if r['path'] and Path(r['path'])==dest]
    if len(ours)!=1:raise ValueError('MyLitleOPT must have one enabled directory descriptor')
    return rows,ours[0],stamp


_session177=ContextVar('mlopt_inventory177',default=None)


@contextmanager
def inventory_session177():
    """Keep one private descriptor snapshot through a single projection.
    A retry may replace the whole projection. Recheck the surviving snapshot
    before the handoff, then release it, including on failure.
    """
    scope={}
    token=_session177.set(scope)
    def finish():
        if 'key' in scope:
            key=scope['key']
            if _inventory177(*key)!=scope['value']:
                raise ValueError('Playset changed while building MyLitleOPT. Please retry.')
            scope.clear()
        # A late read for the main-menu label must not retain an archive
        # catalogue for the lifetime of the running game.
        scope['finished']=True
    try:
        yield finish
    finally:
        _session177.reset(token)


def inventory(profile,mod):
    scope=_session177.get()
    key=(profile,mod)
    if scope is None or scope.get('finished'):
        rows,i,_=_inventory177(*key)
    else:
        if scope.get('key')!=key:
            value=_inventory177(*key)
            scope.update(key=key,value=value)
        snapshot,i,_=scope['value']
        rows=[dict(row) for row in snapshot]
    return rows,rows[i]

def provider(rows,relative,ours):
    found=[row for row in rows if row!=ours and root183(row) is not None and (root183(row)/relative).is_file()]
    return found[-1] if found else None

def definitions(game,rows):
    if any(root183(row) is None for row in rows):raise ValueError('Unverified resource provider')
    folders=[game,*[root183(row) for row in rows]]
    keys=set()
    for folder in folders:
        for path in (folder/'common/strategic_resources').rglob('*.txt'):
            document=Document(path.read_text(encoding='utf-8-sig'))
            if any(token.value=='inline_script' for token in document.tokens):
                raise ValueError('Dynamic resource definitions require the engine')
            root=Block(document,-1,len(document.tokens))
            if any(key.startswith('@') and a!=b for key,a,b in root.properties()):
                raise ValueError('Variable resource identifiers require the engine')
            keys.update(document.top_keys())
    return keys

def layout_plan(rows,ours,active,base,info):
    if any(root183(row) is None for row in rows):return None
    if '1623423360' not in active:return base
    source=provider(rows,LAYOUT,ours)
    if not source:return base
    text=(root183(source)/LAYOUT).read_text(encoding='utf-8-sig')
    info['sources'][LAYOUT]=dict(mod=source['id'],sha256=digest(text.encode('utf-8')))
    try:
        output=build_layout(text)
        info['adapters'].append('uiod_vivarium_no3d')
    except (ValueError,StopIteration):
        output=text
        info['warnings'].append('Unknown UIOD layout; preserved source layout without compacting')
    if source['order']>ours['order']:
        info['warnings'].append('UIOD override requires MyLitleOPT after the effective discoveries provider')
    return output.encode('utf-8')

def resource_override(name,rows,ours,proof,known,info):
    source=provider(rows,name,ours)
    if source is None:return None
    raw=(root183(source)/name).read_bytes(); evidence=proof['files'][name]
    if digest(raw)!=evidence['sha256']:
        info['warnings'].append('Changed resource-group source retained: '+name)
        return None
    text,count=trim_resources(raw.decode('utf-8-sig'),set(evidence['missing']),known)
    if source['order']>ours['order']:
        info['warnings'].append('Resource override requires MyLitleOPT after its provider: '+name)
    if not count:return None
    info['removed_unresolved_references'][name]=count
    info['sources'][name]=dict(mod=source['id'],sha256=digest(raw))
    # This engine database expects UTF-8 without BOM (unlike localization files).
    return text.encode('utf-8')

def resource_plan(game,mod,rows,ours,active,info):
    result={name:None for name in RESOURCE_FILES}
    if '2411818376' not in active:return result
    proof=read_json(mod/'native/ui_compat/proven_missing.json')
    base=game/'common/strategic_resources/00_strategic_resources.txt'
    if digest(base.read_bytes())!=proof['base_resources_sha256']:
        info['warnings'].append('Resource baseline changed; trimming disabled')
        return result
    try:known=definitions(game,rows)
    except (OSError,ValueError):
        info['warnings'].append('Resource definitions cannot be completely read; trimming disabled')
        return result
    for name in RESOURCE_FILES:result[name]=resource_override(name,rows,ours,proof,known,info)
    if info['removed_unresolved_references']:info['adapters'].append('dark_blue_unresolved_resources')
    return result

def music_plan(rows,ours,active,info):
    result={MUSIC_GFX:None}
    if not {'2411818376','1993018111'}.issubset(active):return result
    if any(root183(row) is None for row in rows):return result
    source=provider(rows,MUSIC_GFX,ours)
    texture=provider(rows,MUSIC_TEXTURE,ours)
    if source is None or texture is None:return result
    if texture['id']!='1993018111':return result
    if source['order']>ours['order']:
        info['warnings'].append('Music strip override requires MyLitleOPT after its graphics provider')
        return result
    raw=(root183(source)/MUSIC_GFX).read_bytes()
    try:result[MUSIC_GFX]=corrected(raw,(root183(texture)/MUSIC_TEXTURE).read_bytes())
    except ValueError as error:
        info['warnings'].append(str(error))
        return result
    info['sources'][MUSIC_GFX]=dict(mod=source['id'],sha256=digest(raw),texture_mod=texture['id'])
    info['adapters'].append('dark_blue_dark_ui_music_strip')
    return result

def plan(profile,mod,game,compatibility=None):
    rows,ours=inventory(profile,mod); active=detect(rows)
    require_framework(profile,rows)
    info=dict(schema=1,detected={key:MODS[key] for key in active},adapters=[],warnings=[],
              sources={},removed_unresolved_references={},native_components_unchanged=True)
    base=(mod/'native/ui_compat/base/discoveries_view.gui').read_bytes()
    outputs={}
    def apply(name,run,required=None):
        from content import UISELECT169
        omit=getattr(compatibility,'omit169',())
        if UISELECT169.get(name) in omit or (name=='giga' and 122 in omit and 123 in omit):
            info['warnings'].append(name+': disabled by user')
            return
        if compatibility is not None and required and not compatibility.enabled(required):
            info['warnings'].append(name+': dependency unavailable'); return
        # A patch builds its whole result first. A failed patch publishes none
        # of its files; other independent compatibility patches can continue.
        import copy
        tentative=copy.deepcopy(info)
        try:
            result=run(tentative)
            if name=='giga' and (122 in omit or 123 in omit):
                from .giga_optimization import ACTIONS,WRAPPERS
                for path in result:
                    if (122 if path in (ACTIONS,WRAPPERS) else 123) in omit:
                        result[path]=None
                        tentative.get('sources',{}).pop(path,None)
            if name=='population_cyber' and any(result.get(p) is None for p in CYBER_OUTPUTS):
                # This patch protects persistent aggregate population during
                # conversion. Its own legacy parser reports skips as warnings.
                # A partial result is therefore not safe to silently accept.
                raise ValueError('Population conversion wrappers unavailable: '+
                                 '; '.join(tentative['warnings'][len(info['warnings']):]))
        except (OSError,ValueError,KeyError,StopIteration) as error:
            if name=='population_cyber':
                from compatibility import SegmentFailure
                raise SegmentFailure('scripts_population',error) from error
            info['warnings'].append(name+' disabled: '+str(error)); return
        info.clear();info.update(tentative);outputs.update(result)
    def population_plan(i):
        try:
            from .population_cyber import OUTPUTS, plan_cyber
        except (ImportError,SyntaxError) as error:
            raise ValueError('Population conversion generator unavailable: '+str(error)) from error
        if OUTPUTS!=CYBER_OUTPUTS:raise ValueError('Population conversion output contract changed')
        return plan_cyber(game,rows,ours,i)
    apply('layout',lambda i:{LAYOUT:layout_plan(rows,ours,active,base,i)},'content_vivarium')
    apply('resources',lambda i:resource_plan(game,mod,rows,ours,active,i))
    apply('standalone',lambda i:standalone_plan(game,mod,rows,ours,active,i))
    apply('music',lambda i:music_plan(rows,ours,active,i))
    apply('giga44',lambda i:plan_giga44(game,mod,rows,ours,i))
    apply('giga',lambda i:plan_giga(profile,game,mod,rows,ours,i))
    apply('focus',lambda i:plan_focus(profile,game,rows,ours,i))
    apply('smo46',lambda i:plan_smo46(game,mod,rows,ours,i))
    # Private to this projection. Missing, invalid or outdated certificates
    # never disable an adapter or its ordinary source/descriptor checks.
    index=None
    inactive=False
    if compatibility is not None and compatibility.enabled('startup_index143'):
        owners=compatibility.policy['nodes']['startup_index143'].get('mods',())
        # Only a fresh portable projection can omit inactive adapters.
        # Never miss a deletion of a static file or an earlier adapter's output.
        inactive=bool(owners) and not any(r.get('id') in owners for r in rows) and all(
            name not in outputs and name not in compatibility.policy['content']
            for name in (*ACOT_OUTPUTS,*ACOT_LOC_OUTPUTS))
    if (not inactive and compatibility is not None and compatibility.enabled('startup_index143')):
        try:
            from .startup_index143 import load
            index=load(compatibility)
        except (ImportError,SyntaxError,OSError,KeyError,ValueError,TypeError) as error:
            info['warnings'].append('Startup index unavailable, using full parsing: '+str(error))
    validate=index.validate if index is not None else Document
    # 142 is restricted to the temporary portable projection. Older launchers
    # keep their existing managed-file list. Never publish two editions of a file.
    def acot142(i):
        try:
            from .temporary_acot142 import plan as make_overrides
        except (ImportError,SyntaxError) as error:
            raise ValueError('Optional ACOT/AOT generator unavailable') from error
        return make_overrides(profile,game,rows,ours,i,compatibility.game_hash,validate,compatibility)
    if compatibility is not None and not inactive:
        apply('acot142',acot142,'temporary_acot142')
    if not inactive:
        apply('acot46',lambda i:plan_acot46(game,mod,rows,ours,i,validate))
        apply('acot_localization',lambda i:plan_acot_localization(game,mod,rows,ours,i,index))
    if index is not None:
        info.setdefault('optimization_compat',{})['startup_index143']=dict(index.stats)
    apply('population_cyber',population_plan,'scripts_population')
    legacy150(profile,mod,rows,ours,outputs,info,compatibility)
    return outputs,info


def legacy150(profile,mod,rows,ours,outputs,info,compatibility):
    """The entire lifetime of these independent results is one local projection."""
    if len(rows)<2 or compatibility is None:return
    import re
    import importlib.util
    stats=info.setdefault('optimization_compat',{}).setdefault('legacy150',{})
    stats['providers']=[dict(mod=r.get('id'),version=r.get('supported_version')) for r in rows if r!=ours]
    try:
        if (not compatibility.build178('acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38')
                or not compatibility.enabled('_core') or ours!=rows[-1]
                or any(root183(r) is None or not root183(r).is_dir() for r in rows)
                or len({root183(r) for r in rows})!=len(rows)):
            stats['skip']='Unverified providers, ordering or image'
            return
        for row in rows:
            text=(profile/row['descriptor']).read_text('utf-8-sig')
            if re.search(r'(?i)\breplace_path\s*=',text):
                stats['skip']='A provider replaces a directory'
                return
    except (ValueError,OSError) as exc:
        stats['skip']=type(exc).__name__
        return
    root=Path(__file__).resolve().parent
    for name in ('legacy_technology150','legacy_sbtg150','legacy_bpvr150','legacy_bts150','legacy_text150'):
        if name in ('legacy_bpvr150','legacy_bts150') and any(r['opaque'] for r in rows):
            stats[name]=dict(applied=False,reason='Requires physical Workshop folders')
            continue
        if not compatibility.enabled(name):
            stats[name]=dict(applied=False,reason='preflight')
            continue
        try:
            expected=compatibility.policy['nodes'][name]['files']
            for rel,h in expected.items():
                src=root.parent/rel
                if src.resolve()!=src or digest(src.read_bytes())!=h:
                    raise ValueError('Adapter changed after preflight')
            path=root/(name+'.py')
            spec=importlib.util.find_spec(__package__+'.'+name)
            if (not spec or Path(spec.origin).resolve()!=path or (spec.cached and Path(spec.cached).exists())
                    or digest(path.read_bytes())!=expected['ui_compat/'+path.name]):
                raise ValueError('Unknown optional module')
            adapter=importlib.util.module_from_spec(spec)
            spec.loader.exec_module(adapter)
            trial=outputs.copy()
            note=adapter.apply(rows,trial)
            if any(trial.get(k) is not v or k not in trial for k,v in outputs.items()):
                raise ValueError('Another adapter already owns that file')
            fresh={k:v for k,v in trial.items() if k not in outputs}
            if bool(fresh)!=note['applied'] or len({k.casefold() for k in trial})!=len(trial):
                raise ValueError('Inconsistent outputs')
            for k,v in fresh.items():
                p=mod/k
                if (type(v) is not bytes or not k.startswith(('interface/','common/','localisation/'))
                        or p.resolve()!=p or not p.is_relative_to(mod) or p.exists()):
                    raise ValueError('Projection collision')
            outputs.update(fresh)
            stats[name]=note
        except (ImportError,SyntaxError,ValueError,OSError,KeyError,IndexError,TypeError,AttributeError,RuntimeError) as err:
            stats[name]=dict(applied=False,reason=str(err)[:160])

