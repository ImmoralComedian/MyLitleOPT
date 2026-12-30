"""Only add scope guards to two exact local originals in our temporary projection."""
import hashlib
from pathlib import Path
from ui_compat.selection import inventory, root183
from ui_compat.script import Block, Document

_guard=b'\t\texists = fromfrom\n\t\texists = fromfrom.fleet\n'
RULES={
 'paragon174':(
  'events/paragon_events_2.txt',
  '9269c7003b815fbdb697644556c13918666dff951390964e900389edcbb0b046',
  b'\tid = paragon_2.1005\n\thide_window = yes\n\tis_triggered_only = yes\n',
  b'\n\ttrigger = {\n'+_guard+b'\t\texists = fromfromfrom\n\t}\n',
  'ce333122d0f1dae2651a2248ac1cef0ca421f5c1e5a5dacf7e3ad1df92b6d4cc'),
 'shroud174':(
  'events/shroud_events.txt',
  'b042c54cc0e775d4e3de90df25426f65f7c43c8ed3443b0f8525b346fde806de',
  b'\tid = shroud.12150\n\thide_window = yes\n\tis_triggered_only = yes\n\n\ttrigger = {\n',
  _guard,
  '43c95d3596135c7287bf972bb112bae582f4718ab0edff19894882f0a987a21e')}
def digest(data):
    return hashlib.sha256(data).hexdigest()

def guard(profile,dest,game,name,plan):
    rel,original,anchor,insert,final=RULES[name]
    if (plan.image_mode!='exact' and not getattr(plan, 'file_group177', lambda _: False)(name)):return 'unsupported image'
    if not plan.enabled('combat_core') or {66,67}<=set(getattr(plan,'omit169',())):
        return 'accelerated space combat off'
    dest=Path(dest)
    base=profile/'.mylitleopt-portable'
    marker=dest/'.mlopt-owned'
    if (dest.parent!=base or not dest.name.startswith('run-') or dest.resolve()!=dest or
        marker.resolve()!=marker or marker.read_text()!='MyLitleOPT.Stellaris.Windows'):
        raise ValueError('Unowned event destination')
    rows,ours=inventory(profile,dest)
    for r in rows:
        if r==ours:continue
        if root183(r) is None or not root183(r).is_dir():return 'opaque mod'
        other=root183(r)/rel
        if other.exists() or other.resolve()!=other:return 'external event provider'
        doc=Document((profile/r['descriptor']).read_text('utf-8-sig'))
        if any(k.lower()=='replace_path' for k,a,b in Block(doc,-1,len(doc.tokens)).properties()):
            return 'external path replacement'
    source=game/rel
    if not source.is_file() or source.resolve()!=source or source.stat().st_size>1048576:
        return 'unsupported input'
    raw=source.read_bytes()
    if digest(raw)!=original or raw.count(anchor)!=1:return 'input changed'
    out=raw.replace(anchor,anchor+insert,1)
    if digest(out)!=final:raise ValueError('Unverified event projection')
    path=dest/rel
    if path.exists() or path.resolve()!=path:return 'event already projected or linked'
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('xb') as f:
        if f.write(out)!=len(out):raise OSError('Incomplete event projection')
    if digest(path.read_bytes())!=final:raise ValueError('Event verification failed')
    return 'applied'
