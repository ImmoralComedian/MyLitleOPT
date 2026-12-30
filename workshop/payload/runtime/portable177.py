"""Independent, file-only profile. This module cannot admit native code.
All results belong to the existing temporary projection, never the game or a save.
The standard native plan, including every rejection, remains unchanged.
"""
import json
from pathlib import Path
import re
import content as c
from ui_compat.selection import descriptor, inventory
from ui_compat.script import Block,Document

# File names, namespaces, values and output types are a closed list. An option
# may be used only if the corresponding original is present, unique and exact.
DEFINES={
    34:('NPop','99','199'), 35:('NGameplay','18','90'),
    46:('NAI','0.35','0.60'), 47:('NGameplay','5','90'),
    63:('NGameplay','1.0','0.5'), 64:('NGameplay','30','90'),
    75:('NGameplay','0.025','0.005')}
HAB='common/megastructures/habitats.txt'
TRIGGER='common/scripted_triggers/zz_mlo_ai_expansion.txt'
VIEW='interface/discoveries_view.gui'
PARTICLE='gfx/FX/particle.shader'
ERRORS=(ValueError,TypeError,OSError,KeyError,IndexError,AttributeError,ImportError,SyntaxError,RuntimeError,OverflowError)

class Ineligible(ValueError): pass

def require(test,code):
    if not test:raise Ineligible(code)

def read_local(root,key,limit=16777216):
    file=c.child(root,key)
    require(file==root/key and file.is_file() and file.stat().st_size<=limit,'missing_or_linked')
    data=file.read_bytes()
    require(len(data)<=limit,'oversize')
    return data

def verified(root,key,expected):
    data=read_local(root,key)
    require(c.digest(data)==expected,'source_changed')
    return data

def live_mods(profile,rel,edition):
    entry=c.enabled_package(profile)
    require(entry and entry[0]==rel and all(entry[1].get(k)==edition[k] for k in
            ('build','version','game_sha256','compatibility_sha256','compatibility_schema')),'package_changed')
    origin=descriptor(profile,rel,0)
    require(not origin['opaque'] and origin['path'],'missing_package')
    rows,ours=inventory(profile,Path(origin['path']))
    raw=(profile/'dlc_load.json').read_bytes()
    cfg=json.loads(raw.decode('utf-8-sig'),object_pairs_hook=c.unique166)
    names=cfg['enabled_mods']
    require(type(names)==list and [m['descriptor'] for m in rows]==names and names.count(rel)==1
            and len({n.replace('\\','/').lower() for n in names})==len(rows),'ambiguous_playset')
    roots=set()
    stamp=[c.digest(raw)]
    mods=[]
    for row in rows:
        path=c.descriptor(profile,row['descriptor'])
        src=path.read_bytes()
        stamp.append(c.digest(src))
        require(not row['opaque'] and row['path'],'opaque_mod')
        root=Path(row['path'])
        require(root.is_dir() and root not in roots,'unverified_mod')
        roots.add(root)
        if row==ours:continue
        pairs=Document(src.decode('utf-8-sig'))
        masks=set()
        for key,a,b in Block(pairs,-1,len(pairs.tokens)).properties():
            if key.lower()!='replace_path':continue
            val=pairs.tokens[a].value.strip('"').replace('\\','/').strip('/').casefold()
            require(a==b and val and '..' not in val.split('/'),'invalid_replace_path')
            masks.add(Path(val).as_posix().casefold())
        mods.append((root,masks))
    return stamp,mods

def masked(key,masks):
    key=key.casefold()
    return any(s=='.' or key==s or key.startswith(s+'/') for s in masks)

def free(mods,*names):
    for root,masks in mods:
        for name in names:
            require(not masked(name,masks) and not (root/name).exists(),'other_provider')

def define_values(folder):
    result={k:[] for k in c.DEFINE169.values()}
    if not folder.exists():return result
    require(folder.resolve()==folder and folder.is_dir(),'unsafe_defines')
    for f in folder.iterdir():
        if f.suffix.casefold()!='.txt':continue
        txt=read_local(folder,f.name,4194304).decode('utf-8-sig')
        doc=Document(txt)
        for group,a,b in Block(doc,-1,len(doc.tokens)).properties():
            if a==b:continue
            for key,x,y in Block(doc,a,b).properties():
                if key.upper() in result:
                    result[key.upper()].append((group,doc.tokens[x].value if x==y else None))
    return result

def collect(profile,rel,game,runtime,edition,plan):
    require(not plan.enabled('_core') and plan.image_mode=='unsupported','wrong_route')
    require(not plan.attempts and not plan.population_supported,'wrong_state')
    stamp,mods=live_mods(profile,rel,edition)
    prefs=c.preferences166(profile)
    omit=c.expand169(c.offline169(prefs))
    preset=prefs['preset']
    if mods:require(prefs['allow_other_mods'],'mixed_disabled')
    groups={}
    skipped={}
    outputs={}
    nodes=plan.policy['nodes']
    def dependency(node):
        require(node not in plan.input_failures177,'input_changed')
        for key,value in nodes[node]['files'].items():verified(runtime,key,value)
    def submit(name,ids,fn):
        if any(i in omit for i in ids):
            skipped[name]='preset'
            return
        try:
            files=fn()
            require(all(k not in outputs and isinstance(data,bytes) and data and
                    k.startswith(('common/','events/','gfx/FX/','interface/')) and
                    k.endswith(('.txt','.shader','.gui')) for k,data in files.items()),'invalid_outputs')
            require(files,'no_match')
        except Ineligible as error:skipped[name]=str(error)
        except ERRORS:skipped[name]='unverified'
        else:
            outputs.update(files)
            groups[name]=sorted(files)
    # Each define has its own output. A change to one corresponding game value,
    # including a definition owned by another mod, cannot affect a neighbour.
    if not set(DEFINES)<=omit:
        try:
            values=define_values(game/'common/defines')
            providers=[]
            for root,masks in mods:
                require(not masked('common/defines',masks) and not any(s.startswith('common/defines/') for s in masks),'external_defines')
                providers.append(define_values(root/'common/defines'))
        except ERRORS:values=None
        def defined(i):
            field=c.DEFINE169[i]
            section,vanilla,wanted=DEFINES[i]
            require(values and values[field]==[(section,vanilla)],'changed_define')
            require(not any(p[field] for p in providers),'other_provider')
            dest='common/defines/zz_mlo177_'+str(i)+'.txt'
            free(mods,dest)
            return {dest:(section+' = { '+field+' = '+wanted+' }\n').encode('ascii')}
        for i in DEFINES:submit('define_'+str(i),[i],lambda:defined(i))
    def restore(key,owner):
        dependency(owner)
        free(mods,key)
        rule,=[v for v in c.read(runtime/'overrides.json') if v['path']==key]
        raw=verified(game,key,nodes[owner]['game_files'][key])
        return c.materialize(rule,raw)
    def habitats():
        dependency('content_expansion')
        free(mods,TRIGGER)
        # Another name can also supply the same trigger or central complex.
        for root,_ in mods:
            for folder,token in (('common/scripted_triggers',b'mlo_ai_habitat_start_allowed'),
                                 ('common/megastructures',b'habitat_central_complex')):
                for file in (root/folder).glob('*.txt'):
                    require(token not in read_local(root,folder+'/'+file.name).lower(),'other_provider')
        return {HAB:restore(HAB,'content_habitats'),
                TRIGGER:verified(runtime,'data/'+TRIGGER,nodes['content_expansion']['files']['data/'+TRIGGER])}
    submit('habitats',[45],habitats)
    submit('vivarium',[100],lambda:{VIEW:restore(VIEW,'content_vivarium')})
    submit('particles',[102],lambda:{PARTICLE:restore(PARTICLE,'content_particles')})

    def living():
        dependency('living_standard1741')
        import living_standard1741 as ls
        for root,masks in mods:
            for name,key in ((ls.STANDARD,'living_standard_good'),(ls.TRIGGER,'is_robotic_species')):
                require(not masked(name,masks) and not ls.provides(root,name,key),'other_provider')
        files={k:verified(game,k,h) for k,h in ls.INPUTS.items()}
        data=ls.guarded(files[ls.STANDARD])
        require(c.digest(data)==ls.OUTPUT,'output_changed')
        return {ls.STANDARD:data}
    submit('living_standard1741',[],living)

    def deficit():
        dependency('ai_deficit175')
        import ai_deficit175 as ai
        for root,masks in mods:
            require(not any(masked(k,masks) for k in ai.FILES) and not ai.conflicts(root),'other_provider')
        files={k:verified(game,k,h) for k,h in ai.FILES.items()}
        data=ai.rewrite(files[ai.PATH])
        require(c.digest(data)==ai.OUTPUT,'output_changed')
        return {ai.PATH:data}
    submit('ai_deficit175',[155],deficit)
    if 145 not in omit:
        try:
            dependency('scripts172')
            import scripts172 as batch
        except ERRORS:skipped['scripts172']='module_changed'
        else:
            def chain(key,rule):
                free(mods,key)
                data,n,b=batch.group(verified(game,key,rule[0]))
                require([c.digest(data),n,b]==rule[1:],'output_changed')
                return {key:data}
            for key,rule in batch.RULES.items():
                submit('batch_'+Path(key).stem,[145],lambda:chain(key,rule))
    return dict(preset=preset,mods=1+len(mods),groups=groups,skipped=skipped),outputs,(stamp,prefs)

def preview(profile,rel,game,runtime,edition,plan):
    try:
        meta,outputs,stamp=collect(profile,rel,game,runtime,edition,plan)
    except ERRORS as error:
        plan.portable177=dict(active=[],pending=[],outputs=[],skipped={'profile':str(error) if isinstance(error,Ineligible) else 'unverified'})
        return None
    plan.portable177=dict(preset=meta['preset'],mods=meta['mods'],active=[],pending=sorted(meta['groups']),
                          skipped=meta['skipped'],outputs=[])
    if not outputs:return None
    return meta,outputs,stamp

def publish(profile,rel,game,runtime,edition,plan,preview_data,projection,station_check,status,start):
    """No executable launch authority here. Only the normal, unmodified game
    callback may run after an explicit user choice and revalidation."""
    if not station_check(profile,'native',plan.package_build):
        plan.portable177.update(pending=[],consent='station_declined')
        plan.save(profile)
        status(profile,'station_recovery_declined',enabled=False,compatibility=plan.report())
        return 0
    require(preview_data==collect(profile,rel,game.parent,runtime,edition,plan),'inputs_changed')
    meta,outputs,_=preview_data
    before=c.digest((profile/'dlc_load.json').read_bytes())
    original=c.descriptor(profile,rel).read_bytes()
    with projection(profile,rel,runtime,game.parent,compatibility=plan) as info:
        journal=profile/c.JOURNAL
        record=c.read(journal)
        dest=c.child(profile/'.mylitleopt-portable',record['projection'])
        require(dest.parent==profile/'.mylitleopt-portable' and dest.name.startswith('run-') and
                record['descriptor']==rel and record['id']==c.ID and record['game']==str(game.parent.resolve())
                and (dest/'.mlopt-owned').read_text()==c.ID and info['mining151']['mode']=='native','invalid_projection')
        require(not (set(f.name for f in dest.iterdir())-{'.mlopt-owned'}),'unexpected_projection')
        for key,data in outputs.items():
            path=c.child(dest,key)
            require(path==dest/key,'invalid_path')
            path.parent.mkdir(parents=True,exist_ok=True)
            with path.open('xb') as f:require(f.write(data)==len(data),'incomplete_write')
            require(read_local(dest,key)==data,'corrupt_output')
        import base64
        record['files']=sorted(['.mlopt-owned',*outputs])
        c.atomic(journal,json.dumps(record).encode())
        require(c.digest((profile/'dlc_load.json').read_bytes())==before and
                c.digest(c.descriptor(profile,rel).read_bytes())==record['temporary'] and
                base64.b64decode(record['original'],validate=True)==original and c.preferences166(profile)==preview_data[2][1],
                'playset_changed')
        require(c.digest(game.read_bytes())==plan.game_hash,'game_changed')
        plan.portable177.update(active=sorted(meta['groups']),pending=[],outputs=sorted(outputs))
        plan.save(profile)
        status(profile,'running',enabled=True,native=False,compatibility=plan.report())
        code=start()
        status(profile,'closed',enabled=True,native=False,exit_code=code,compatibility=plan.report())
        return code
