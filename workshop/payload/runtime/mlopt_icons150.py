import json,re
from contextlib import contextmanager
from pathlib import Path
import content
from ui_compat import selection

NODE='interface_lazy_icons'
GAME='acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38'
RECIPES='optional/icon_recipes.json'
SOURCE='mlopt_icons150.py'
MENU=('main','frontend','load','matchmaking','start','menu','new_game','settings')
INSERT='\t\tlegacy_lazy_load = yes\n'

def require(ok,reason):
    if not ok:raise ValueError(reason)
def folded(paths):
    return {p.replace('\\','/').casefold() for p in paths}

def prepare(profile,rel,runtime,game,dest,plan):
    require(plan.enabled(NODE) and plan.enabled('_core'),'optional stage unavailable')
    require(plan.build178(GAME),
            'unsupported game image')
    require(plan.package_version=='183.0' and plan.package_build==content.read(runtime/'edition.json')['build'],'unsupported package')
    node=plan.policy['nodes'][NODE]
    require(node['kind']=='optional' and node['requires']==['_core'],'invalid ownership')
    rows,ours=selection.inventory(profile,dest)
    require(len(rows)==1 and not ours['opaque'] and ours['descriptor']==rel,'single-mod profile required')
    require(set(node['files'])=={SOURCE,RECIPES},'missing asset contract')
    for key in [SOURCE,RECIPES]:
        data=content.child(runtime,key).read_bytes()
        require(content.digest(data)==node['files'][key],'changed optional source')
    recipes=json.loads(data)
    targets=[r['path'] for r in recipes]
    require(len(folded(targets))==len(targets)==14,'duplicate or missing output')
    require(all(re.fullmatch(r'interface/[a-z_]+\.gfx',t) for t in targets),'unexpected output name')
    reserved=folded(selection.MANAGED)|folded(plan.policy['content'])
    reserved.update(f.relative_to(dest).as_posix().casefold() for f in dest.rglob('*'))
    require(not (reserved&folded(targets)),'output already owned')
    expected=node['game_files']
    listing={p.relative_to(game).as_posix():p for p in (game/'interface').rglob('*')
             if p.suffix.lower()=='.gfx' or (p.suffix.lower()=='.gui' and
                ('game_setup' in p.parts or p.stem.startswith(MENU)))}
    require(len(expected)==150 and set(listing)==set(expected) and set(targets)<=set(expected),
            'interface inventory changed')
    # All checks are fresh, including files validated in compatibility.plan.
    from compatibility import _verify_files151
    requests=[(game,name,expected[name],name in targets) for name in listing]
    source={}
    for name,(ok,data) in zip(listing,_verify_files151(requests),strict=True):
        if isinstance(data,OSError):
            raise data
        require(ok,'changed game input')
        if name in targets:source[name]=data
    result={}
    for record in recipes:
        name=record['path']
        require(record['base']==expected[name],'base differs from admission')
        require(all(isinstance(x,list) or x==INSERT for x in record['parts']),'unexpected insertion')
        result[name]=content.materialize(record,source[name])
    require(sum(part==INSERT for r in recipes for part in r['parts'])==1850,'wrong icon count')
    return result

def _exclusive(path,raw):
    with path.open('xb') as f:
        if f.write(raw)!=len(raw):raise OSError('incomplete optional write')
    if content.digest(path.read_bytes())!=content.digest(raw):raise OSError('optional output mismatch')

class _DiscardOptional(Exception):pass

@contextmanager
def projection(profile,rel,runtime,game,plan):
    """Retry only preparation of a fresh private content folder before first yield."""
    standard=content._base_projection150
    if not plan.enabled(NODE):
        with standard(profile,rel,runtime,game,compatibility=plan) as info:yield info
        return
    config=profile/'dlc_load.json'
    selection_hash=content.digest(config.read_bytes())
    original=content.descriptor(profile,rel).read_bytes()
    journal=profile/content.JOURNAL
    handed_off=False
    try:
        with standard(profile,rel,runtime,game,compatibility=plan) as info:
            state=content.read(journal)
            dest=content.child(profile/'.mylitleopt-portable',state['projection'])
            require(state['id']==content.ID and state['descriptor']==rel and
                    (dest/'.mlopt-owned').read_text()==content.ID,'unknown projection')
            try:
                outputs=prepare(profile,rel,runtime,game,dest,plan)
            except (OSError,ValueError,TypeError,KeyError,IndexError,OverflowError) as fault:
                plan.disable(NODE,str(fault));outputs={}
            if outputs:
                try:
                    for key,data in outputs.items():
                        path=content.child(dest,key)
                        require(path.parent==(dest/'interface').resolve(),'unexpected projection path')
                        # The optional vivarium layout may not have created interface/.
                        require(path.parent.parent==dest.resolve(),'foreign interface directory')
                        path.parent.mkdir(exist_ok=True)
                        _exclusive(path,data)
                    state['files'].extend(outputs)
                    content.atomic(journal,json.dumps(state).encode())
                except (OSError,ValueError) as fault:
                    raise _DiscardOptional(str(fault)) from fault
            require(content.digest(config.read_bytes())==selection_hash and
                    content.digest(content.descriptor(profile,rel).read_bytes())==state['temporary'],
                    'selection changed during preparation')
            if outputs:info=dict(info,lazy_icons150=dict(files=len(outputs),sprites=1850))
            handed_off=True
            yield info
    except _DiscardOptional as fault:
        if handed_off:raise
        # The base layer recovered the descriptor and discarded the entire private tree.
        require(not journal.exists() and not dest.exists() and
                content.descriptor(profile,rel).read_bytes()==original and
                content.digest(config.read_bytes())==selection_hash,'projection recovery incomplete')
        plan.disable(NODE,'private projection discarded: '+str(fault))
        with standard(profile,rel,runtime,game,compatibility=plan) as info:yield info
