"""M155. Temporary single-player override of the eight verified vanilla deficit situations."""
from hashlib import sha256
from pathlib import Path
import re
from ui_compat.selection import inventory, root183
from ui_compat.script import Block, Document

NAME='ai_deficit175'
PATH='common/situations/02_deficit_situations.txt'
EVENTS='events/situation_deficit_events.txt'
RESOURCES='common/strategic_resources/00_strategic_resources.txt'
EFFECTS='common/scripted_effects/00_scripted_effects.txt'
FILES={PATH:'87cdf69d9f777ba7f232ea1fad031217211d332f7da4fd809606c3b297ecf972',
       EVENTS:'ff60fb356827e5f473bc3f7f2035681c6d5d10c322d8a189a05c57f1d41b4dea',
       RESOURCES:'200ce4abfcfaf02509409441bc6116607fb56617c16dd7856ade856c622c6d41',
       EFFECTS:'733bf7fdbf3a2d65edbbbebe18e37c2e9eb4772f3f8ac24df963f2017785afb9'}
OUTPUT='a4bf77641a2ce569eae8cbf076fcf74704ea4f18388ae2641024c3b1bbe58212'
CATEGORIES=dict(energy=110,mineral=130,food=145,consumer_goods=160,alloys=175,
                rare_crystals=190,volatile_motes=205,exotic_gases=220)
KEYS={'situation_'+k+'_deficit':v for k,v in CATEGORIES.items()}
# potential is evaluated on the prospective empire. Situation effects and abort
# checks run in situation scope. Always ask about the CURRENT owner, never a flag.
AI='owner = { is_ai = yes is_multiplayer = no }'
KEEP='OR = { is_ai = no is_multiplayer = yes }'

def rewrite(raw):
    if sha256(raw).hexdigest()!=FILES[PATH]:raise ValueError('Unverified deficit situations')
    doc=Document(raw.decode('utf-8'))
    root=Block(doc,-1,len(doc.tokens))
    if {k for k,a,b in root.properties() if a!=b}!=set(KEYS):raise ValueError('Unknown deficit definition')
    edits=[]
    def inner(b):
        return doc.text[doc.tokens[b.opening].end:doc.tokens[b.closing].start].strip()
    def replace(b,body):
        edits.append((b.start,b.end,b.key+' = {\n\t\t'+body+'\n\t}'))
    for key,number in KEYS.items():
        sit=root.child(key)
        p=sit.child('potential')
        edits.append((doc.tokens[p.opening].end,doc.tokens[p.opening].end,'\n\t\t'+KEEP))
        # Already running situations, including a handover from a human.
        a=sit.child('on_abort')
        if sit.property('abort_trigger'):
            old=sit.child('abort_trigger')
            if not inner(old).startswith('owner = { country_uses_'):raise ValueError('Unexpected abort rule')
            replace(old,'OR = {\n\t\t\t'+AI+'\n\t\t\t'+inner(old)+'\n\t\t}')
        else:
            edits.append((a.start,a.start,'abort_trigger = { '+AI+' }\n\t'))
        # No bailout on AI abort. Preserve the two vanilla resource checks as-is.
        replace(a,'if = {\n\t\t\tlimit = { owner = { '+KEEP+' } }\n\t\t\t'+
                inner(a).replace('\n','\n\t')+'\n\t\t}')
        # A loaded situation at the threshold might complete before its first abort check.
        fin=sit.child('on_progress_complete')
        if fin.child('hidden_effect').child('situation_event').scalar('id')!='deficit.'+str(number):
            raise ValueError('Unexpected deficit event')
        # Keep the game's description unconditional. Its scripted effect contains
        # only tooltip/custom_tooltip. Only the real event is conditional.
        if fin.scalar('country_defaulted_in_situation_tooltip')!='yes':
            raise ValueError('Missing default tooltip')
        if [k for k,_,_ in fin.properties()]!=['country_defaulted_in_situation_tooltip','hidden_effect']:
            raise ValueError('Unexpected deficit completion')
        effect=fin.child('hidden_effect')
        replace(fin,'country_defaulted_in_situation_tooltip = yes\n\t\tif = {\n\t\t\tlimit = { '+AI+' }\n\t\t\thidden_effect = { destroy_situation = this }\n\t\t}\n\t\telse = {\n\t\t\thidden_effect = {\n\t\t\t\t'+
                inner(effect).replace('\n','\n\t\t')+'\n\t\t\t}\n\t\t}')
    text=doc.text
    for start,end,new in sorted(edits,reverse=True):
        text=text[:start]+new+text[end:]
    Document(text)
    return text.encode()

# This exact Plentiful Traditions file differs in one cap property only.
# It is never replaced. Require all eight original resource -> situation links too.
PLENTIFUL='11e02a94a603d6fc86b5eab15d4f43b59ed2255547ed1001bcac56115e3d41b6'
def supported_resources(file):
    if file.resolve()!=file or not file.is_file() or file.stat().st_size>1048576:return False
    data=file.read_bytes()
    if sha256(data).hexdigest() not in (FILES[RESOURCES],PLENTIFUL):return False
    doc=Document(data.decode('utf-8-sig'))
    top=Block(doc,-1,len(doc.tokens))
    return all(top.child('minerals' if k=='mineral' else k).scalar('deficit_situation')=='situation_'+k+'_deficit'
               for k in CATEGORIES)

def conflicts(folder):
    # Don't shadow definitions supplied by a playset, even in a different file.
    for rel in FILES:
        file=folder/rel
        if rel==RESOURCES and supported_resources(file):continue
        if file.exists() or file.resolve()!=file:return True
    for rel,keys in (('common/situations',set(KEYS)),
                     ('common/strategic_resources',{'minerals' if k=='mineral' else k for k in CATEGORIES}),
                     ('common/scripted_effects',{'country_defaulted_effect','country_defaulted_in_situation_tooltip'})):
        base=folder/rel
        if not base.exists():continue
        for f in base.rglob('*.txt'):
            if f.resolve()!=f or not f.is_file() or f.stat().st_size>4194304:return True
            if f==folder/RESOURCES and supported_resources(f):continue
            content=f.read_bytes().lower()
            if any(k.encode() in content for k in keys):
                doc=Document(content.decode('utf-8-sig'))
                if keys.intersection(doc.top_keys()):return True
    # In a different event file a duplicated id would have undefined load order.
    ev=folder/'events'
    if ev.is_dir():
        for f in ev.rglob('*.txt'):
            if f.resolve()!=f or not f.is_file() or f.stat().st_size>8388608:return True
            data=f.read_bytes()
            if re.search(rb'(?im)^\s*namespace\s*=\s*"?deficit\b',data):return True
    return False

def guard(profile,dest,game,plan):
    if (plan.image_mode!='exact' and not getattr(plan, 'file_group177', lambda _: False)(NAME)) or not plan.enabled(NAME) or 155 in getattr(plan,'omit169',()):
        return 'unverified or inactive'
    marker=dest/'.mlopt-owned'
    if (dest.parent!=profile/'.mylitleopt-portable' or not dest.name.startswith('run-') or
        dest.resolve()!=dest or marker.resolve()!=marker or marker.read_text()!='MyLitleOPT.Stellaris.Windows'):
        raise ValueError('Unowned situation directory')
    rows,ours=inventory(profile,dest)
    for row in rows:
        if row==ours:continue
        if root183(row) is None or not root183(row).is_dir():return 'opaque mod'
        doc=Document((profile/row['descriptor']).read_text('utf-8-sig'))
        if any(k.lower()=='replace_path' for k,_,_ in Block(doc,-1,len(doc.tokens)).properties()):
            return 'external path replacement'
        if conflicts(root183(row)):return 'other mod defines deficit inputs'
    if any((dest/k).exists() for k in FILES):return 'projection collision'
    originals={k:(game/k).read_bytes() for k in FILES}
    if any(sha256(data).hexdigest()!=FILES[k] for k,data in originals.items()):return 'input changed'
    data=rewrite(originals[PATH])
    if sha256(data).hexdigest()!=OUTPUT:raise ValueError('Unexpected deficit output')
    target=dest/PATH
    if target.resolve()!=target:raise ValueError('Linked deficit path')
    target.parent.mkdir(parents=True,exist_ok=True)
    with target.open('xb') as stream:
        if stream.write(data)!=len(data):raise OSError('Incomplete deficit projection')
    if target.read_bytes()!=data:raise ValueError('Deficit output verification failed')
    return 'applied'
