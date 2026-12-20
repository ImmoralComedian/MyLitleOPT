"""Read enabled descriptors and build an override plan without touching sources."""
import hashlib, json
from pathlib import Path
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

def descriptor(profile,relative,order):
    path=(profile/relative).resolve()
    if not path.is_relative_to((profile/'mod').resolve()) or path.suffix!='.mod':
        raise ValueError('Unsupported mod descriptor path')
    document=Document(path.read_text(encoding='utf-8-sig'))
    root=Block(document,-1,len(document.tokens))
    folder=root.scalar('path')
    return dict(id=root.scalar('remote_file_id'),name=root.scalar('name'),order=order,
                version=root.scalar('version'),supported_version=root.scalar('supported_version'),
                path=str((profile / folder).resolve()) if folder else None,
                opaque=bool(root.scalar('archive')) or not folder,descriptor=relative)

def inventory(profile,mod):
    config=read_json(profile/'dlc_load.json')
    rows=[descriptor(profile,item,index) for index,item in enumerate(config.get('enabled_mods',[]))]
    ours=[r for r in rows if r['path'] and Path(r['path']).resolve()==mod.resolve()]
    if len(ours)!=1:raise ValueError('MyLitleOPT must have one enabled directory descriptor')
    return rows,ours[0]

def provider(rows,relative,ours):
    found=[row for row in rows if row!=ours and row['path'] and (Path(row['path'])/relative).is_file()]
    return found[-1] if found else None

def definitions(game,rows):
    if any(row['opaque'] for row in rows):raise ValueError('An active mod uses opaque archived content')
    folders=[game,*[Path(row['path']) for row in rows]]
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
    if '1623423360' not in active:return base
    source=provider(rows,LAYOUT,ours)
    if not source:return base
    text=(Path(source['path'])/LAYOUT).read_text(encoding='utf-8-sig')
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
    raw=(Path(source['path'])/name).read_bytes(); evidence=proof['files'][name]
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
    if any(row['opaque'] for row in rows):return result
    source=provider(rows,MUSIC_GFX,ours)
    texture=provider(rows,MUSIC_TEXTURE,ours)
    if source is None or texture is None:return result
    if texture['id']!='1993018111':return result
    if source['order']>ours['order']:
        info['warnings'].append('Music strip override requires MyLitleOPT after its graphics provider')
        return result
    raw=(Path(source['path'])/MUSIC_GFX).read_bytes()
    try:result[MUSIC_GFX]=corrected(raw,(Path(texture['path'])/MUSIC_TEXTURE).read_bytes())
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
        if compatibility is not None and required and not compatibility.enabled(required):
            info['warnings'].append(name+': dependency unavailable'); return
        # A patch builds its whole result first. A failed patch publishes none
        # of its files; other independent compatibility patches can continue.
        import copy
        tentative=copy.deepcopy(info)
        try:
            result=run(tentative)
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
        return make_overrides(profile,game,rows,ours,i,compatibility.game_hash,validate)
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
        if (compatibility.image_mode!='exact' or compatibility.game_hash!='acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38'
                or not compatibility.enabled('_core') or ours!=rows[-1]
                or any(r['opaque'] or not r['path'] or not Path(r['path']).is_dir() for r in rows)
                or len({r['path'].casefold() for r in rows})!=len(rows)):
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

