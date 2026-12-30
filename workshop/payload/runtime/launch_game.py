"""Main entry for the portable Windows Steam edition of MyLitleOPT."""
import ctypes
import base64
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import subprocess
import sys

RUNTIME=Path(__file__).resolve().parent
sys.path.insert(0,str(RUNTIME))
from content import atomic, child, digest, enabled_package, projection, read, recover
from ui_compat.launch import launch_lock

def previous_for_profile(runtime,profile):
    # Preserve a different playset that still uses the recognized personal rev90.
    conf=profile/'dlc_load.json'
    if not conf.is_file(): return None
    saved=read(runtime.parent/'install-state.json')['original']
    old=json.loads(base64.b64decode(saved).decode('utf-8-sig'))['exePath']
    entry=Path(old)
    if not entry.is_absolute() or entry.name.casefold()!='mylitleoptlauncher.exe' or not entry.is_file(): return None
    if digest(entry.read_bytes())!='a08e676bd64bac83d65fe83f233ea4e61112606ce77c8d55ac81e6bbac36d566': return None
    from ui_compat.selection import descriptor
    for i,rel in enumerate(read(conf).get('enabled_mods',[])):
        try: row=descriptor(profile,rel,i)
        except FileNotFoundError: continue
        if row['path'] and Path(row['path']).resolve()==entry.parent.parent.resolve():
            return entry
    return None

def profile_dir(args):
    for arg in args:
        if arg.casefold().startswith('-userdir='): return Path(arg.split('=',1)[1]).resolve()
    documents=ctypes.create_unicode_buffer(32768)
    if ctypes.windll.shell32.SHGetFolderPathW(None,5,None,0,documents)!=0:
        raise OSError('Windows Documents folder unavailable')
    return Path(documents.value)/'Paradox Interactive/Stellaris'

def status(profile,state,**extra):
    info=dict(state=state,utc=datetime.now(timezone.utc).isoformat(),telemetry=False,**extra)
    atomic(profile/'mylitleopt_runtime.json',json.dumps(info,ensure_ascii=False,indent=2).encode())

def restore_cfg(value,raw,runtime):
    if isinstance(value,list): return [restore_cfg(v,raw,runtime) for v in value]
    if not isinstance(value,dict): return value
    if set(value)=={'$dll'}: return str(child(runtime/'dll',value['$dll']))
    if set(value)=={'$bytes'}:
        offset,size,checksum=value['$bytes']
        data=raw[offset:offset+size]
        if len(data)!=size or digest(data)!=checksum: raise ValueError('Original game code differs from release')
        return list(data)
    return {k:restore_cfg(v,raw,runtime) for k,v in value.items()}

# Inserted into the candidate launcher at build time.
PLANNING153=('ai_orders153','ai_decisions153')

# 165.3 defaults apply only after the existing version, profile and dependency checks.
# A missing file selects the reviewed preset. A malformed override fails closed locally.
def _selection1653(path,build,*,planning=False):
    import stat
    try:
        info=path.lstat()
    except FileNotFoundError:
        return PLANNING153 if planning else True
    if (not stat.S_ISREG(info.st_mode) or info.st_size>512 or
            getattr(info,'st_file_attributes',0)&stat.FILE_ATTRIBUTE_REPARSE_POINT):
        raise ValueError('Unsafe MyLitleOPT setting '+path.name)
    def unique(items):
        values={}
        for key,value in items:
            if key in values:raise ValueError('Duplicate setting key '+key)
            values[key]=value
        return values
    with path.open('rb') as f:raw=f.read(513)
    if len(raw)>512:raise ValueError('Oversized MyLitleOPT setting')
    obj=json.loads(raw.decode('utf-8-sig'),object_pairs_hook=unique)
    if not isinstance(obj,dict) or set(obj)!={'build','enable'} or obj['build'] not in (build,'e70ee57b67fe3373913da12f28e0bd6dfd994db873bb31b6bb727f4950f65bbc','68d7d259414a0823e09a863488fc020cd53678120bb0d4d22dc6c95e3aa879d8'):
        raise ValueError('Invalid or obsolete MyLitleOPT setting '+path.name)
    choice=obj['enable']
    if choice is False:raise ValueError('Disabled in '+path.name)
    if planning:
        if (not isinstance(choice,list) or any(x not in PLANNING153 for x in choice) or
                len(choice)!=len(set(choice))):
            raise ValueError('Unknown AI planning option')
        return tuple(choice)
    if choice is not True:raise ValueError('Invalid MyLitleOPT option '+path.name)
    return True


def _policy153(profile,rel,edition,plan):
    enabled=()
    reason='Planning experiment not selected'
    try:
        # Native handlers independently
        # validate the current world, player, country and multiplayer state.
        if (not plan.build178(edition['game_sha256']) or
                plan.package_version!='183.0' or plan.package_build!=edition['build']):
            raise ValueError('Planning requires the exact package and game')
        if not getattr(plan,'profile166',False):
            raise ValueError('Planning requires an admitted playset')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
                ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Planning descriptor mismatch')
        path=profile/'mylitleopt_planning153.json'
        enabled=_selection1653(path,plan.package_build,planning=True)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        reason=str(fault)
    for name in PLANNING153:
        if name not in enabled and plan.enabled(name):
            plan.disable(name,reason)


# Optional fleet table optimization. Configuration is local to this exact build.
FLEET154='fleet_empty154'

def _policy154(profile,rel,edition,plan):
    if not plan.enabled(FLEET154):
        return
    try:
        if (not plan.build178(edition['game_sha256']) or
                plan.package_version!='183.0' or plan.package_build!=edition['build'] or
                not plan.enabled('modifier_numeric')):
            raise ValueError('Fleet table requires the exact package, game and fleet handlers')
        if not getattr(plan,'profile166',False):
            raise ValueError('Fleet table requires an admitted playset')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
                ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Fleet table descriptor mismatch')
        path=profile/'mylitleopt_fleet154.json'
        _selection1653(path,plan.package_build)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(FLEET154,str(fault))


# Optional job projection optimization. Configuration is local to this exact build.
JOB156='job_projection156'

def _policy156(profile,rel,edition,plan):
    if not plan.enabled(JOB156):
        return
    try:
        if (not plan.build178(edition['game_sha256']) or
                plan.package_version!='183.0' or plan.package_build!=edition['build']):
            raise ValueError('Job projection requires the exact package and game')
        if not getattr(plan,'profile166',False):
            raise ValueError('Job projection requires an admitted playset')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
                ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Job projection descriptor mismatch')
        path=profile/'mylitleopt_projection156.json'
        _selection1653(path,plan.package_build)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(JOB156,str(fault))


# Keep physical stations. 151 recovery is still available.
def _policy160(profile,rel,edition,plan):
    plan.disable('ai_mining151','163 retains physical orbital stations')
    name='production160'
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('Annual AI production needs the exact admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Annual AI production descriptor mismatch')
        option=profile/'mylitleopt_annual161.json'
        _selection1653(option,plan.package_build)
        plan.production160_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _calendar1601(profile,rel,edition,plan,name):
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('AI calendar needs the exact admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('AI calendar descriptor mismatch')
        option=profile/'mylitleopt_calendar1601.json'
        _selection1653(option,plan.package_build)
        plan.calendar1601_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _ministers162(profile,rel,edition,plan):
    name='ministers162'
    plan.ministers162_admitted=None
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('AI ministers need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('AI minister descriptor mismatch')
        option=profile/'mylitleopt_ministers162.json'
        _selection1653(option,plan.package_build)
        plan.ministers162_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _station163(profile,rel,edition,plan):
    name='station163'
    plan.station163_admitted=None
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.enabled('modifier_numeric') or not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('AI stations need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('AI station descriptor mismatch')
        option=profile/'mylitleopt_station163.json'
        _selection1653(option,plan.package_build)
        plan.station163_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))


def _station_ownership163(scripts,current):
    """Transfer both sites as one unit, after component selection. Preserve the baseline on refusal."""
    if not current.enabled('station163'):return scripts
    try:
        ordered=[k for k,_ in scripts]
        if (ordered.count('station163')!=1 or ordered.count('modifier_numeric')!=1
            or ordered.index('modifier_numeric')>=ordered.index('station163')):
            raise ValueError('Missing station dependencies or wrong installation order')
        idx=ordered.index('modifier_numeric')
        head,body=scripts[idx][1].split(';\n',1)
        if not head.startswith('const cfg='):raise ValueError('Unknown numeric preamble')
        cfg=json.loads(head[len('const cfg='):])
        sites=cfg['summary']['sites']
        transfer=[s for s in sites if s['export']=='fleet150_prepare']
        if ([s['site'] for s in transfer]!=[0x2f09ba,0x3a6c47] or
            any(s['tail'] or s['prefix'] or s['resume'] for s in transfer)):
            raise ValueError('Unknown station targets')
        h=scripts[ordered.index('station163')][1].split(';\n',1)[0]
        if not h.startswith('const cfg=') or json.loads(h[len('const cfg='):])['sites']!=[
            dict(site=s['site'],before=s['before'],export='prepare163')for s in transfer]:
            raise ValueError('Incompatible station preflight')
        cfg['summary']['sites']=[s for s in sites if s['export']!='fleet150_prepare']
        projected=list(scripts)
        projected[idx]=('modifier_numeric','const cfg='+json.dumps(cfg)+';\n'+body)
        return projected
    except (ValueError,TypeError,KeyError,AttributeError,IndexError) as fault:
        current.disable('station163',str(fault))
        return [(k,v) for k,v in scripts if current.enabled(k)]

def _event1631(profile,rel,edition,plan):
    name='event1631'
    plan.event1631_admitted=None
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('Open events need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Open event descriptor mismatch')
        option=profile/'mylitleopt_event1631.json'
        _selection1653(option,plan.package_build)
        plan.event1631_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _evade164(profile,rel,edition,plan):
    name='evade164'
    plan.evade164_admitted=None
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('AI evasion need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('AI evasion descriptor mismatch')
        option=profile/'mylitleopt_evade164.json'
        _selection1653(option,plan.package_build)
        plan.evade164_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _atlas164(profile,rel,edition,plan):
    name='atlas164'
    plan.atlas164_admitted=None
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.enabled('station163') or not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('System index need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('System index descriptor mismatch')
        option=profile/'mylitleopt_atlas164.json'
        _selection1653(option,plan.package_build)
        plan.atlas164_admitted=plan.package_build
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))



def _atlas_projection164(scripts,current):
    """The indexed variant includes the station code at the same two sites.
    Either one module owns all three sites, or the original projection stays."""
    name='atlas164'
    if not current.enabled(name):return [(k,v) for k,v in scripts if k!=name]
    try:
        labels=[k for k,_ in scripts]
        if (not current.enabled('station163') or
            any(labels.count(k)!=1 for k in ('modifier_numeric','station163',name)) or
            not labels.index('modifier_numeric')<labels.index('station163')<labels.index(name)):
            raise ValueError('Missing or reordered index dependency')
        def cfg(label):
            line=scripts[labels.index(label)][1].split(';\n',1)[0]
            if not line.startswith('const cfg='):raise ValueError('Unexpected adapter preamble')
            return json.loads(line[len('const cfg='):])
        older=cfg('station163')
        newer=cfg(name)
        if (any(s['export']=='fleet150_prepare' for s in cfg('modifier_numeric')['summary']['sites']) or
            len(older['sites'])!=2 or len(newer['sites'])!=3 or newer['sites'][:2]!=older['sites'] or
            newer['sites'][2]['site']!=0x2ef8bb or newer['sites'][2]['export']!='dispatch164' or
            newer['types']!=older['types'] or newer['guards'][:-1]!=older['guards'] or
            newer['world']!=older['world']):
            raise ValueError('Unexpected index contract')
        combined=scripts[labels.index(name)]
        return [combined if k=='station163' else (k,v) for k,v in scripts if k!=name]
    except (ValueError,TypeError,KeyError,AttributeError,IndexError) as fault:
        current.disable(name,str(fault))
        return [(k,v) for k,v in scripts if current.enabled(k)]

def _fleet1642(profile,rel,edition,plan,name):
    assert name in ('orders1642','access1642')
    setattr(plan,name+'_admitted',None)
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            (name=='access1642' and not plan.enabled('community_diplomacy')) or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('AI fleet schedules need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('AI fleet schedules descriptor mismatch')
        option=profile/('mylitleopt_'+name+'.json')
        _selection1653(option,plan.package_build)
        setattr(plan,name+'_admitted',plan.package_build)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _daily165(profile,rel,edition,plan,name):
    assert name in ('links165','cooldowns165','arrival165')
    setattr(plan,name+'_admitted',None)
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            (name=='links165' and not plan.enabled('community_diplomacy')) or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('Daily optimization need the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Daily optimization descriptor mismatch')
        option=profile/('mylitleopt_'+name+'.json')
        _selection1653(option,plan.package_build)
        setattr(plan,name+'_admitted',plan.package_build)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _weekly1651(profile,rel,edition,plan,name):
    assert name=='deadlines1651'
    setattr(plan,name+'_admitted',None)
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('Weekly diplomacy needs the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Weekly diplomacy descriptor mismatch')
        option=profile/('mylitleopt_'+name+'.json')
        _selection1653(option,plan.package_build)
        setattr(plan,name+'_admitted',plan.package_build)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def _regen1652(profile,rel,edition,plan,name):
    assert name=='regen1652'
    setattr(plan,name+'_admitted',None)
    if not plan.enabled(name):return
    try:
        if (not plan.build178(edition['game_sha256']) or
            plan.package_version!='183.0' or plan.package_build!=edition['build'] or
            (name=='regen1652' and not plan.enabled('community_diplomacy')) or
            not plan.population_supported or not plan.enabled('population_core') or
            not getattr(plan,'profile166',False)):
            raise ValueError('Ship regeneration needs the exact game, admitted playset and recovery')
        entry=getattr(plan,'entry166',None)
        if not entry or entry[0]!=rel or any(entry[1][k]!=edition[k] for k in
            ('version','build','game_sha256','compatibility_schema','compatibility_sha256')):
            raise ValueError('Ship regeneration descriptor mismatch')
        option=profile/('mylitleopt_'+name+'.json')
        _selection1653(option,plan.package_build)
        setattr(plan,name+'_admitted',plan.package_build)
    except (ValueError,OSError,TypeError,KeyError,AttributeError) as fault:
        plan.disable(name,str(fault))

def sources(runtime,edition,raw,compatibility=None):
    if compatibility is None:
        for name,h in edition['dlls'].items():
            if digest(child(runtime/'dll',name).read_bytes())!=h: raise ValueError('Repair.cmd: '+name)
    result=[]
    for name in edition['adapters']:
        if name in ('regen1652',) and (compatibility is None or
            getattr(compatibility,name+'_admitted',None)!=edition['build']):continue
        if name in ('deadlines1651',) and (compatibility is None or
            getattr(compatibility,name+'_admitted',None)!=edition['build']):continue
        if name in ('links165','cooldowns165','arrival165') and (compatibility is None or
            getattr(compatibility,name+'_admitted',None)!=edition['build']):continue
        if name in ('access1642','orders1642') and (compatibility is None or
            getattr(compatibility,name+'_admitted',None)!=edition['build']):continue
        if name=='atlas164' and (compatibility is None or
            getattr(compatibility,'atlas164_admitted',None)!=edition['build']):continue
        if name=='evade164' and (compatibility is None or
            getattr(compatibility,'evade164_admitted',None)!=edition['build']):continue
        if name=='event1631' and (compatibility is None or
            getattr(compatibility,'event1631_admitted',None)!=edition['build']):continue
        if name=='station163' and (compatibility is None or
            getattr(compatibility,'station163_admitted',None)!=edition['build']):continue
        if name=='ministers162' and (compatibility is None or
            getattr(compatibility,'ministers162_admitted',None)!=edition['build']):continue
        if name in ('science1601','designation1601') and (compatibility is None or
            getattr(compatibility,'calendar1601_admitted',None)!=edition['build']):continue
        if name=='production160' and (compatibility is None or
            getattr(compatibility,'production160_admitted',None)!=edition['build']):continue
        if (name in PLANNING153 or name in (FLEET154,JOB156)) and compatibility is None:continue
        if name in ('flagscan172','expiry172','shipload172') and compatibility is None:continue
        if name.startswith('month173_'):
            if compatibility is None:continue
            if (not compatibility.build178(edition['game_sha256']) or
                compatibility.package_version!=edition['version'] or compatibility.package_build!=edition['build'] or
                not getattr(compatibility,'profile166',False)):
                compatibility.disable(name,'Monthly forecasts need the exact build and a verified profile')
                continue
        if compatibility is not None and not compatibility.enabled(name):continue
        folder=runtime/'adapters'
        try:
            cfg=restore_cfg(read(folder/(name+'.json')),raw,runtime)
            if name.startswith('month173_'):
                for offset,length,checksum in cfg.pop('footprints'):
                    part=raw[offset:offset+length]
                    if len(part)!=length or digest(part)!=checksum:raise ValueError('Changed monthly caller')
                known={n for n,_ in result}
                if not set(compatibility.policy['nodes'][name]['requires'])-{'_core'}<=known:
                    raise ValueError('Missing lifecycle or provider')
            if name=='community_diplomacy':cfg['sight169']='vision136' not in getattr(compatibility,'options166',{}).get('off169',())
            from content import pick169
            pick169(name,cfg,compatibility)
            disabled169=getattr(compatibility,'options166',{}).get('off169',())
            if name=='community_diplomacy' and 'economy138' in disabled169:cfg['economy138']['mode']=0
            if name=='ui_common' and 'input135' in disabled169:cfg['input135']['mode']=0
            body=(folder/(name+'.js')).read_text(encoding='utf-8')
        except Exception as error:
            if compatibility is None:raise
            compatibility.disable(name,'Adapter preflight: '+str(error))
            continue
        result.append((name,'const cfg='+json.dumps(cfg)+';\n'+body))
    if compatibility is not None:
        result=[(n,s) for n,s in result if compatibility.enabled(n)]
    return result

def confirmed_priority(childproc):
    """Only show a star for a verified High job and main thread at +2."""
    from win_owned import k,HIGH_PRIORITY_CLASS,process_priority
    if childproc.priority_policy!='job_high_main15_workers13':
        return False
    # priority_lock has already declared GetThreadPriority and checked the job.
    return (process_priority(childproc.pi.process,None)==HIGH_PRIORITY_CLASS
            and k.GetThreadPriority(childproc.pi.thread)==2)

def native(game,args,profile,scripts,info,runtime,compatibility=None):
    from win_owned import k,HIGH_PRIORITY_CLASS
    from worker_start460 import GatedChildJob
    from system_loader import install_agents,selected_systems
    from compatibility import SegmentFailure
    agents=[]
    try:
        childproc=GatedChildJob([game,*args],game.parent,None,None,visible=True,priority_class=HIGH_PRIORITY_CLASS,compatibility=compatibility)
    except Exception as error:
        raise SegmentFailure('_core',error) from error
    installing='_core'
    try:
        import shutdown_lifetime
        lifetime=childproc.session.create_script(shutdown_lifetime.source())
        agents.append(lifetime);lifetime.load()
        lifetime_info=lifetime.exports_sync.ready()
        if not lifetime_info['installed']: raise RuntimeError('CRT lifetime guard was rejected')
        installed=install_agents(childproc.session,scripts,childproc.tid,agents,records=read(runtime/'system_bindings460.json'))
        boosted=confirmed_priority(childproc)
        annotation={'label':None}
        if compatibility is None or compatibility.enabled('_marker'):
            installing='_marker'
            import version_marker
            marker_source=version_marker.source(game,boosted=boosted,compatibility=compatibility)
            if marker_source is None:raise ValueError('Version marker was not admitted')
            marker=childproc.session.create_script(marker_source)
            agents.append(marker);marker.load()
            annotation=marker.exports_sync.ready()
            if not annotation['installed']: raise RuntimeError('Version marker was rejected')
        if compatibility is not None and compatibility.enabled('settings167'):
            installing='settings167'
            import settings167
            needed={k for k in read(runtime/'edition.json')['settings167']['order'] if compatibility.enabled(k)}
            needed.update(n for n in ('community_diplomacy','ui_common') if compatibility.enabled(n))
            if 'atlas164' in needed:needed.discard('station163')
            if not needed<=set(installed):raise ValueError('Missing prepared component')
            settings167.install(childproc.session,agents,runtime,profile,game,compatibility,info['settings167'],boosted=boosted)
        installing='_core'
        data=dict(enabled=True,shutdown_lifetime=lifetime_info,components=installed,systems=selected_systems(installed),version_marker=annotation['label'],ui_compat=info,
                  worker_count='engine_default',cpu_policy='os_default',priority_class=childproc.priority_class,
                  priority_policy=childproc.priority_policy,priority_confirmed=boosted)
        if compatibility is not None:
            data['compatibility']=compatibility.report()
        status(profile,'running',pid=childproc.pid,**data)
        installing='_core'
        childproc.resume()
        installing=None  # Runtime failures are NEVER automatically retried.
        k.WaitForSingleObject(childproc.pi.process,0xffffffff)
        code=childproc.poll()
    except SegmentFailure:
        raise
    except Exception as error:
        if installing and not childproc.resumed:
            raise SegmentFailure(installing,error) from error
        raise
    finally:
        childproc.close()
        if childproc.session:
            try: childproc.session.detach()
            except Exception: pass
    status(profile,'closed',pid=None,exit_code=code,**data)
    return code


# Conservative exposure record owned by MyLitleOPT. It does not inspect saves.
def _orbital_warning151(profile):
    import ctypes
    from setup_notice import game_language
    msg=('В этом профиле ранее была доступна экспериментальная добыча ИИ. Сейчас возврат станций недоступен. '
        'Не открывайте партию с убранными станциями. Для возврата нужен совместимый выпуск MyLitleOPT. '
        'Продолжить для новой игры или партии без активной автоматической добычи?'
        if game_language(profile)=='l_russian' else
        'Experimental AI extraction was available in this profile. Station recovery is currently unavailable. '
        'Do not open a converted campaign. Recovery requires a compatible MyLitleOPT build. '
        'Continue for a new campaign or a save without active automatic extraction?')
    from setup_notice import translation175
    msg=translation175(game_language(profile)[2:]).get('mining',msg)
    return ctypes.windll.user32.MessageBoxW(None,msg,'MyLitleOPT 151',0x134)==6

def _orbital_check151(profile,mode,build=None):
    path=profile/'mylitleopt_mining151_notice.json'
    if mode=='opt_in':
        if not path.exists():
            atomic(path,json.dumps(dict(id='MyLitleOPT.Stellaris.Windows',first_exposure=build,
                note='Does not imply any saved game was converted')).encode())
        return True
    if mode=='return_only' or not path.exists():return True
    return _orbital_warning151(profile)


def compatible_launch(game,args,profile,rel,runtime,edition,raw):
    from compatibility import plan,run_attempts,check_launch_file
    from dlc_components import select_components
    result=plan(runtime,edition,raw,game.parent)
    if (result.image_mode=='unsupported' and '_core' not in result.input_failures177 and
            result.disabled.get('_core','').startswith(('PE layout/headers changed','Shared or unclassified image changed',
                                                        'Reported variant failed the protected image checks'))):
        # A Win64 executable with an incompatible layout or shared section
        # may still accept ordinary data. Never grant a native capability.
        from ai_population_notice import confirm_data177
        try:
            path=child(runtime,'portable177.py')
            contract=result.policy.get('portable177',{})
            if contract.get('schema')!=1 or digest(path.read_bytes())!=contract.get('module'):
                raise ValueError('File-only compatibility module changed')
            import portable177
            preview=portable177.preview(profile,rel,game.parent,runtime,edition,result)
        except (ValueError,OSError,ImportError,SyntaxError,KeyError,TypeError):
            preview=None
            result.portable177=dict(active=[],pending=[],outputs=[],skipped={'profile':'module_unavailable'})
        if preview is not None:
            result.save(profile)
            if not confirm_data177(profile,result.portable177):
                result.portable177.update(pending=[],consent='declined')
                result.save(profile)
                status(profile,'compatibility_declined',enabled=False,compatibility=result.report())
                return 0
            result.portable177['consent']='accepted'
            try:
                return portable177.publish(profile,rel,game,runtime,edition,result,preview,
                    projection,_orbital_check151,status,lambda:subprocess.call([game,*args],cwd=game.parent))
            except Exception:
                result.portable177.update(active=[],pending=[],outputs=[],stopped=True)
                result.save(profile)
                status(profile,'data_launch_stopped',enabled=False,compatibility=result.report())
                raise
    from content import configure166,stable166,choose168
    configure166(profile,rel,game.parent,result)
    result.entry166=enabled_package(profile) if result.profile166 else None
    _policy153(profile,rel,edition,result)
    _policy154(profile,rel,edition,result)
    _policy156(profile,rel,edition,result)
    _policy160(profile,rel,edition,result)
    _evade164(profile,rel,edition,result)
    _fleet1642(profile,rel,edition,result,'access1642')
    _fleet1642(profile,rel,edition,result,'orders1642')
    _daily165(profile,rel,edition,result,'links165')
    _daily165(profile,rel,edition,result,'cooldowns165')
    _daily165(profile,rel,edition,result,'arrival165')
    _weekly1651(profile,rel,edition,result,'deadlines1651')
    _regen1652(profile,rel,edition,result,'regen1652')
    _event1631(profile,rel,edition,result)
    _station163(profile,rel,edition,result)
    _atlas164(profile,rel,edition,result)
    _ministers162(profile,rel,edition,result)
    for name in ('science1601','designation1601'):_calendar1601(profile,rel,edition,result,name)
    confirmed_fallback=None
    def attempt(current):
        nonlocal confirmed_fallback
        choose168(current)
        stable166(profile,rel,game.parent,current)
        if current.profile166 and enabled_package(profile)!=current.entry166:
            raise ValueError('Package changed during admission')
        _policy153(profile,rel,edition,current)
        _policy154(profile,rel,edition,current)
        _policy156(profile,rel,edition,current)
        _policy160(profile,rel,edition,current)
        _evade164(profile,rel,edition,current)
        _fleet1642(profile,rel,edition,current,'access1642')
        _fleet1642(profile,rel,edition,current,'orders1642')
        _daily165(profile,rel,edition,current,'links165')
        _daily165(profile,rel,edition,current,'cooldowns165')
        _daily165(profile,rel,edition,current,'arrival165')
        _weekly1651(profile,rel,edition,current,'deadlines1651')
        _regen1652(profile,rel,edition,current,'regen1652')
        _event1631(profile,rel,edition,current)
        _station163(profile,rel,edition,current)
        _atlas164(profile,rel,edition,current)
        _ministers162(profile,rel,edition,current)
        for name in ('science1601','designation1601'):_calendar1601(profile,rel,edition,current,name)
        scripts=select_components(sources(runtime,edition,raw,current),game,profile)
        ordered=[k for k,_ in scripts]
        for name in ('science1601','designation1601'):
            if current.enabled(name) and (name not in ordered or 'community_diplomacy' not in ordered
                or ordered.index('community_diplomacy')>ordered.index(name)):
                current.disable(name,'Missing calendar lifecycle')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        if current.enabled('ministers162'):
            sequence=[k for k,_ in scripts]
            if (sequence.count('ministers162')!=1 or any(k in sequence and
                sequence.index(k)>sequence.index('ministers162') for k in PLANNING153)):
                current.disable('ministers162','Missing minister adapter or earlier timer readers')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        if current.enabled('production160'):
            sequence=[k for k,_ in scripts]
            if (not sequence or sequence[-1]!='production160' or
                'community_diplomacy' not in sequence or 'ai_reuse' not in sequence):
                current.disable('production160','Missing common lifecycle or invalid selection order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        if current.enabled(FLEET154):
            selected=[n for n,_ in scripts]
            if not selected or selected[0]!=FLEET154 or 'modifier_numeric' not in selected:
                current.disable(FLEET154,'Fleet table dependency or installation order changed')
                scripts=[(n,b) for n,b in scripts if current.enabled(n)]
        if current.enabled(JOB156):
            selected=[n for n,_ in scripts]
            prefix=[FLEET154,JOB156] if current.enabled(FLEET154) else [JOB156]
            if selected[:len(prefix)]!=prefix or selected.count(JOB156)!=1:
                current.disable(JOB156,'Job projection selection order changed')
                scripts=[(n,b) for n,b in scripts if current.enabled(n)]
        scripts=_station_ownership163(scripts,current)
        if current.enabled('event1631'):
            order=[n for n,_ in scripts]
            if order.count('event1631')!=1 or any(n in order and order.index(n)>order.index('event1631')
                for n in ('modifier_numeric',FLEET154,'station163')):
                current.disable('event1631','Missing event adapter or changed installation order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        if current.enabled('evade164'):
            order=[n for n,_ in scripts]
            if order.count('evade164')!=1 or any(n in order and order.index(n)>order.index('evade164')
                for n in ('modifier_numeric','discarded_ship_list')):
                current.disable('evade164','Missing evasion adapter or changed installation order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        scripts=_atlas_projection164(scripts,current)
        for name in ('access1642','orders1642'):
            if not current.enabled(name):continue
            order=[n for n,_ in scripts]
            if (order.count(name)!=1 or any(n in order and order.index(n)>order.index(name)
                for n in ('modifier_numeric','discarded_ship_list','evade164')) or
                (name=='access1642' and ('community_diplomacy' not in order or
                 order.index('community_diplomacy')>order.index(name)))):
                current.disable(name,'Missing fleet schedule or changed installation order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        for name in ('links165','cooldowns165','arrival165'):
            if not current.enabled(name):continue
            order=[n for n,_ in scripts]
            if (order.count(name)!=1 or any(n in order and order.index(n)>order.index(name)
                for n in ('modifier_numeric','discarded_ship_list','evade164','orders1642','access1642')) or
                (name=='links165' and ('community_diplomacy' not in order or
                 order.index('community_diplomacy')>order.index(name)))):
                current.disable(name,'Missing daily optimization or changed installation order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        for name in ('deadlines1651',):
            if not current.enabled(name):continue
            order=[n for n,_ in scripts]
            if (order.count(name)!=1 or any(n in order and order.index(n)>order.index(name)
                for n in ('modifier_numeric','discarded_ship_list','evade164','orders1642','access1642','links165','cooldowns165','arrival165'))):
                current.disable(name,'Missing AI diplomacy schedule or changed installation order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        for name in ('regen1652',):
            if not current.enabled(name):continue
            order=[n for n,_ in scripts]
            if (order.count(name)!=1 or any(n in order and order.index(n)>order.index(name)
                for n in ('modifier_numeric','discarded_ship_list','evade164','orders1642','access1642','links165','cooldowns165','arrival165','deadlines1651')) or
                'community_diplomacy' not in order or order.index('community_diplomacy')>order.index(name)):
                current.disable(name,'Missing ship update or changed installation order')
                scripts=[(k,v) for k,v in scripts if current.enabled(k)]
        current.save(profile)
        fallback='population' if current.enabled('_core') else 'core'
        if not current.population_supported and confirmed_fallback!=fallback:
            from ai_population_notice import confirm_without_population_adapter
            if not confirm_without_population_adapter(profile,compatibility=True,disabled=current.disabled):
                state='compatibility_declined' if fallback=='core' else 'population_recovery_required'
                status(profile,state,enabled=False,compatibility=current.report())
                return 0
            confirmed_fallback=fallback
        choose168(current)
        with projection(profile,rel,runtime,game.parent,compatibility=current) as info:
            # If the optional UI disappeared while projecting, a disabled
            # handler must never be started in its default-on state. Rebuild
            # the selection with only the physical allow list, before resume.
            if not current.enabled('settings167') and getattr(current,'options166',{}).get('prepared_only'):
                from compatibility import SegmentFailure
                raise SegmentFailure('settings167','Unsupported settings view, reselect without dormant hooks')
            choose168(current)
            current.save(profile)
            if not _orbital_check151(profile,info["mining151"]["mode"],current.package_build):
                status(profile,'station_recovery_required',enabled=False,compatibility=current.report())
                return 0
            if not current.enabled('_core'):
                # Empty owned projection: no old population/script hooks can run.
                # Existing Windows/registry priority policy is left untouched.
                status(profile,'running',enabled=False,compatibility=current.report())
                code=subprocess.call([game,*args],cwd=game.parent)
                status(profile,'closed',enabled=False,exit_code=code,compatibility=current.report())
                return code
            stable166(profile,rel,game.parent,current)
            if any(not current.enabled(k) for k,_ in scripts):
                from compatibility import SegmentFailure
                raise SegmentFailure(next(k for k,_ in scripts if not current.enabled(k)),
                                     'Selection changed while preparing content')
            check_launch_file(game,current)
            return native(game,args,profile,scripts,info,runtime,current)
    return run_attempts(result,attempt,lambda:result.save(profile))

def main(args):
    from win_owned import inventory
    runtime=RUNTIME; game=runtime.parents[1]/'stellaris.exe'
    profile=profile_dir(args); profile.mkdir(parents=True,exist_ok=True)
    with launch_lock():
        if any(p['exe'].casefold()=='stellaris.exe' for p in inventory()): raise RuntimeError('Stellaris is already running')
        recover(profile)
        selected=enabled_package(profile)
        previous=previous_for_profile(runtime,profile)
        if selected:
            if previous: raise ValueError('Выберите одну версию MyLitleOPT в наборе модов. Enable only one MyLitleOPT edition in the playset.')
            rel,marker=selected
            edition=read(runtime/'edition.json')
            raw=game.read_bytes()
            same_build = marker.get('build') == edition['build']
            target = edition['game_sha256'] if same_build else marker.get('game_sha256')
            resilient=edition.get('compatibility_schema')==1
            reason = ('update_required' if not same_build else
                      'unsupported_game' if not resilient and target and digest(raw)!=target else None)
            if reason:
                if reason=='update_required':
                    from auto_update import begin
                    try:pending=begin(runtime,profile,rel,marker,args)
                    except Exception as error:
                        from setup_notice import show_notice
                        status(profile,'update_failed',enabled=False,error=str(error),package_version=marker.get('version'))
                        show_notice(profile,'update_failed',edition,marker)
                        return 1
                    status(profile,'updating',enabled=False,installed_version=edition['version'],
                           package_version=marker.get('version'),**pending)
                    return 0
                from setup_notice import show_notice
                status(profile,reason,enabled=False,installed_version=edition['version'],
                       package_version=marker.get('version'),installed_build=edition['build'],package_build=marker.get('build'))
                show_notice(profile,reason,edition,marker)
                return 0
            args=[a for a in args if not a.casefold().startswith('-threads=')]
            if resilient:return compatible_launch(game,args,profile,rel,runtime,edition,raw)
            from dlc_components import select_components
            scripts=select_components(sources(runtime,edition,raw),game,profile)
            with projection(profile,rel,runtime,game.parent) as info: return native(game,args,profile,scripts,info,runtime)
        # No saved-game inspection: the user selects whether this stock launch
        # uses a new, pre122, or explicitly recovered campaign.
        if read(runtime/'edition.json').get('ai_population_schema'):
            from ai_population_notice import confirm_without_population_adapter
            if not confirm_without_population_adapter(profile):
                status(profile,'population_recovery_required',enabled=False)
                return 0
        if not _orbital_check151(profile,'native'):
            status(profile,'station_recovery_required',enabled=False)
            return 0
        # A disabled or unsubscribed item follows the ordinary game path.
        if not previous: return subprocess.call([game,*args],cwd=game.parent)
    # The personal launcher acquires the same installation lock itself.
    return subprocess.call([previous,*args],cwd=game.parent)

if __name__=='__main__':
    try: sys.exit(main(sys.argv[1:]))
    except Exception as error:
        import traceback
        try: status(profile_dir(sys.argv[1:]),'error',enabled=False,error=str(error),traceback=traceback.format_exc())
        except Exception: pass
        try:
            from ui_compat.optimization_dependencies import MissingOptimizationDependency
        except Exception:
            MissingOptimizationDependency=()  # Keep Repair available if this module is damaged.
        hint='' if isinstance(error,MissingOptimizationDependency) else '\nMyLitleOPT: Repair.cmd'
        ctypes.windll.user32.MessageBoxW(None,str(error)+hint,'MyLitleOPT',0x10)
        sys.exit(1)
