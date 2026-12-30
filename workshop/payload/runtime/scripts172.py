"""Build *only* vetted vanilla chains, from the user's local game, at startup.
   No third-party data or substitutions to another mod's file."""
import hashlib
import re
from pathlib import Path
from ui_compat.selection import inventory, root183
CHAIN = re.compile(r'(?m)(?:^[ \t]*(?:remove_modifier\s*=\s*"?\w+"?|add_modifier\s*=\s*\{\s*modifier\s*=\s*"?\w+"?\s+days\s*=\s*-?\d+\s*\})[ \t]*\n){3,}')
def group(raw):
    s=raw.decode('utf-8')
    crlf='\r\n' in s
    if crlf:s=s.replace('\r\n','\n')
    if 'set_update_modifiers_batch' in s or '\r' in s:raise ValueError('Nested batch or line ending')
    actions=0
    def pack(m):
        nonlocal actions
        run=m.group()
        indent=run[:len(run)-len(run.lstrip(' \t'))]
        commands=run.splitlines()
        if any(not x.startswith(indent) or x[len(indent):].startswith((' ','\t')) for x in commands):
            return run
        actions+=len(commands)
        tag=indent+'set_update_modifiers_batch = '
        return tag+'begin\n'+run+tag+'end\n'
    out=CHAIN.sub(pack,s)
    if crlf:out=out.replace('\n','\r\n')
    return out.encode('utf-8'),actions,out.count('set_update_modifiers_batch = begin')
def digest(raw):return hashlib.sha256(raw).hexdigest()
def apply172(profile,dest,game,plan):
    rows,ours=inventory(profile,dest)
    others=[r for r in rows if r!=ours]
    for r in others:
        if root183(r) is None or not root183(r).is_dir() or re.search(r'(?im)^\s*replace_path\s*=',(profile/r['descriptor']).read_text('utf-8-sig')):
            return []
    outputs=[]
    for rel,rule in RULES.items():
        if any((root183(r)/rel).exists() for r in others):continue
        origin=game/rel
        if not origin.is_file() or origin.resolve()!=origin:continue
        raw=origin.read_bytes()
        if digest(raw)!=rule[0]:continue
        data,n,b=group(raw)
        if [digest(data),n,b]!=rule[1:]:continue
        path=dest/rel
        if path.exists() or path.resolve()!=path:continue
        outputs.append((path,data,rel,n,b))
    # The outer projection owns all outputs. Any write failure rejects it.
    for path,data,rel,n,b in outputs:
        path.parent.mkdir(parents=True,exist_ok=True)
        with path.open('xb') as f:f.write(data)
        if digest(path.read_bytes())!=RULES[rel][1]:raise ValueError('Incomplete batch')
    return [[rel,n,b]for path,data,rel,n,b in outputs]

RULES={'events/on_action_events_1.txt': ['d30c60f535a5d7534d17f0d465cc54616f9dcfccd0feb26d60e93ffb8d7e01e7', '47e5d19bdb96473fb32fe04cc23fb37adc5ceac43079214d221e16e6844ea76d', 71, 6], 'events/distant_stars_events_1.txt': ['fc73f0c4c9bb1a5b3a759de1e399037e5cc7c3caaf02a2e021b243b0de8dbd90', '3341f019f77e9d1d8c1f88dfaeffa26ddda21db08c42f64ac975571b6693823b', 55, 11], 'events/crisis_events_3.txt': ['036d912bad15a15d2dac16729a69a61cf767621750459831c347c4b44334f834', '658069224ec65d16a122b3ada4693e467de41c25240e3a0a9a6ed2ba5cfb601b', 30, 6], 'events/first_contact_dlc_situation_events.txt': ['8f5c4556dbbb333f8164d8e094f6cc90841a65d757668d055a16a975969b167c', 'c5d92b91868006a113f86b545d237c14a001053c717cf732ae9fc22aa3819653', 26, 7], 'events/federations_events_1.txt': ['552564fedb47a6d260a62266c71db1935e125ed2fd0d71aa7656c734a5bf41f3', 'f20531a2bd95efbfc8a5dea3b90bdb17e0e02cdb4652df306339bd43dd8a9735', 3, 1], 'events/colony_events_3.txt': ['4b5ce5e147fa79f8993d473d09275b136884d5016d257685c757f17e1a622642', '5daf246ce9b6d9c7c77dc4fe81780d4d86460bf574a365afca3ebe1fc2ba4925', 8, 2], 'events/shroud_forged_events.txt': ['050c4da4213ed493419f09a872472f64371f272c5a213eb6c1db1cad4a4a0e07', 'd87548250bfd5145243b66307d2654ee0ddc23e097bd6fd383d624edc8cf14bb', 14, 1]}
