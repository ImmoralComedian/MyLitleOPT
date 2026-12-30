"""Rebuild publisher manifests after intentional edits. Run with Python 3.10+."""
import argparse
import hashlib
import json
import re
from pathlib import Path

ID='MyLitleOPT.Stellaris.Windows'

def workshop_id(descriptor):
    entries = re.findall(r'(?im)^[ \t]*remote_file_id[ \t]*=([^\r\n#]*)', descriptor)
    if not entries:
        return None
    if len(entries) != 1:
        raise ValueError('Duplicate remote_file_id in descriptor.mod')
    number = entries[0].strip()
    if number.startswith('"') and number.endswith('"'):
        number = number[1:-1]
    if not re.fullmatch(r'[1-9][0-9]{0,19}', number) or int(number) >= 2**64 - 1:
        raise ValueError('Invalid Workshop item ID in descriptor.mod')
    return number

def update_workshop_link(root):
    number = workshop_id((root/'descriptor.mod').read_text(encoding='utf-8-sig'))
    gui = root/'interface/startup_info_view.gui'
    original = gui.read_bytes()
    updated = original
    url = ('https://steamcommunity.com/sharedfiles/filedetails/?id=' + number).encode() if number else b''
    for pattern, value in ((rb'(?m)^([ \t]*@mlopt_workshop_link_x = )-?[0-9]+', b'32' if number else b'-2048'),
                           (rb'(?m)^([ \t]*web_link = )"[^"\r\n]*"', b'"' + url + b'"')):
        updated, count = re.subn(pattern, lambda m: m[1] + value, updated)
        if count != 1:
            raise ValueError('Expected one Workshop link in startup_info_view.gui')
    if updated != original:
        gui.write_bytes(updated)
def sha(b): return hashlib.sha256(b).hexdigest()
def dump(path,value): path.write_bytes((json.dumps(value,ensure_ascii=False,indent=2)+'\n').encode())
def load(path): return json.loads(path.read_text(encoding='utf-8-sig'))

def checked_version(value):
    # Labels are strings, never floats: 93.10 must remain different from 93.1.
    if not isinstance(value, str) or len(value)>64 or not re.fullmatch(r'[0-9]+(?:\.[0-9]+)+', value):
        raise ValueError('Use a numeric dotted release version, for example 93.4 or 93.10.1')
    return value


def descriptor_version(path, version=None):
    raw=path.read_bytes()
    text=raw.decode('utf-8-sig')
    entries=list(re.finditer(r'(?m)^[ \t]*version[ \t]*=[ \t]*([^\r\n#]+)', text))
    if len(entries)!=1:
        raise ValueError('Expected one version in '+str(path))
    entry=entries[0]
    value=entry[1].strip()
    if len(value)<2 or value[0]!='"' or value[-1]!='"':
        raise ValueError('Expected a quoted version in '+str(path))
    found=checked_version(value[1:-1])
    if version is None or version==found:
        return found, raw
    text=text[:entry.start(1)]+'"'+version+'"'+text[entry.end(1):]
    return found, text.encode('utf-8-sig' if raw.startswith(b'\xef\xbb\xbf') else 'utf-8')


def validate_route_leaf(runtime):
    """The inline movement guard is an independent consumer of the export RVA."""
    cfg=load(runtime/'adapters/route_core.json')
    leaf=cfg['movement']['reset_leaf']
    native=cfg['validation']['native']
    entry=native['exports']['movement_reset']
    if (type(entry) is not int or entry<=0 or native['binary']['exports']['movement_reset']!=entry
            or leaf['rva']!=entry or not leaf['bytes']):
        raise ValueError('movement_reset export and route_core movement guard differ')
    path=native['path']['$dll']
    if Path(path).name!=path or not path.endswith('.dll'):
        raise ValueError('Unexpected route library name')
    image=(runtime/'dll'/path).read_bytes()
    if sha(image)!=native['dll_sha256']:
        raise ValueError('Route library digest mismatch')
    import struct
    pe=struct.unpack_from('<I',image,60)[0]
    if image[pe:pe+4]!=b'PE\0\0' or struct.unpack_from('<H',image,pe+4)[0]!=0x8664:
        raise ValueError('Expected Windows x64 route module')
    count=struct.unpack_from('<H',image,pe+6)[0]
    pos=pe+24+struct.unpack_from('<H',image,pe+20)[0]
    body=bytes(leaf['bytes'])
    for i in range(count):
        off=pos+i*40
        virtual,va,size,raw=struct.unpack_from('<IIII',image,off+8)
        if va<=entry and entry+len(body)<=va+min(virtual,size):
            start=raw+entry-va
            mode=struct.unpack_from('<I',image,off+36)[0]
            if mode&0xe0000000==0x60000000 and image[start:start+len(body)]==body:
                return
    raise ValueError('movement_reset body missing or changed in route library')


def seal(root, version=None):
    payload=root/'payload'; runtime=payload/'runtime'; ep=runtime/'edition.json'
    validate_route_leaf(runtime)
    edition=load(ep); bindings=load(runtime/'system_bindings460.json')
    explicit_version=version is not None
    version=checked_version(edition['version'] if version is None else version)
    descriptors={}
    for path in (root/'descriptor.mod', runtime/'data/descriptor.mod'):
        found, updated=descriptor_version(path, version if explicit_version else None)
        descriptors[path]=(found, updated)
    if not explicit_version and any(found!=version for found,_ in descriptors.values()):
        raise ValueError('Release versions differ; run source/refresh.py --version '+version)
    edition['version']=version
    compatibility={}
    if edition.get('compatibility_schema') is not None:
        if edition['compatibility_schema']!=1: raise ValueError('Unknown compatibility schema')
        policy=load(runtime/'compatibility.json')
        if sha((runtime/'compatibility.json').read_bytes())!=edition['compatibility_sha256']:
            raise ValueError('Regenerate compatibility catalog after review')
        if policy.get('portable177')!={'schema':1,'module':sha((runtime/'portable177.py').read_bytes())}:
            raise ValueError('Review the independent file compatibility contract')
        variant=policy.get('variant178',{})
        profile=runtime/'variant178.json'
        if (variant.get('schema')!=2 or variant['baseline']!=policy['baseline']
                or variant['contract']!=sha(profile.read_bytes()) or variant['sha256']==policy['baseline']):
            raise ValueError('Review the external build compatibility contract')
        proof=load(profile)
        if (proof['excluded']!=['_marker','combat_core'] or len(proof['regions'])!=3 or
                proof['abi']['overlap']!=0 or proof['abi']['changed']!=4 or
                proof['dependencies']!=sha(json.dumps({k:[v['kind'],sorted(v['requires']),v.get('binding')]
                    for k,v in policy['nodes'].items()},sort_keys=True).encode())):
            raise ValueError('Recheck the reviewed build and all dependencies')
        if any(variant.get(k)!=proof[k] for k in ('schema','baseline','sha256','len')):
            raise ValueError('Mismatched compatibility profile')
        if set(edition['adapters'])!={n for n,r in policy['nodes'].items() if r['kind']=='native'}:
            raise ValueError('Every segment requires a reviewed compatibility contract')
        if any(updated!=path.read_bytes() for path,(_,updated) in descriptors.items()):
            raise ValueError('Set descriptor versions BEFORE regenerating the compatibility catalog')
        content={p.relative_to(runtime/'data').as_posix() for p in (runtime/'data').rglob('*') if p.is_file()}
        content.update(row['path'] for row in load(runtime/'overrides.json'))
        if content!=set(policy['content']):raise ValueError('Every content file requires a compatibility contract')
        for name,row in policy['nodes'].items():
            if row['kind']=='native' and sha(json.dumps(bindings[name],sort_keys=True).encode())!=row['binding']:
                raise ValueError('Stale lifetime contract: '+name)
            for path,expected in row['files'].items():
                target=(runtime/path).resolve()
                if not target.is_relative_to(runtime.resolve()) or sha(target.read_bytes())!=expected:
                    raise ValueError('Stale compatibility contract: '+name+'/'+path)
        compatibility={k:edition[k] for k in ('compatibility_schema','compatibility_sha256')}
    for adapter in edition['adapters']:
        if sha((runtime/'adapters'/(adapter+'.js')).read_bytes())!=bindings[adapter]['body_sha256']:
            raise ValueError('Review lifetime bindings before releasing '+adapter)
    index=load(root/'source/native/index.json')
    for row in index.values():
        if sha((root/'source/native'/row['source']).read_bytes())!=row['sha256']:
            raise ValueError('Rebuild the changed C component: '+row['source'])
    for name,expected in edition['dlls'].items():
        if sha((runtime/'dll'/name).read_bytes())!=expected: raise ValueError('Rebuild and update native catalog: '+name)
    def files():
        return {f.relative_to(payload).as_posix():sha(f.read_bytes()) for f in sorted(payload.rglob('*')) if f.is_file() and f!=ep}
    mapping=files()
    mapping['runtime/data/descriptor.mod']=sha(descriptors[runtime/'data/descriptor.mod'][1])
    edition.pop('build',None)
    seed=json.dumps([edition,mapping],sort_keys=True).encode()
    edition['build']=sha(seed)
    update_workshop_link(root)
    for path,(_,updated) in descriptors.items():
        if path.read_bytes()!=updated: path.write_bytes(updated)
    dump(ep,edition)
    mapping['runtime/edition.json']=sha(ep.read_bytes())
    dump(root/'mylitleopt.package.json',{'id':ID,'build':edition['build'],'version':edition['version'],'game_sha256':edition['game_sha256'],**compatibility})
    dump(root/'release.json',dict(schema=1,id=ID,version=edition['version'],build=edition['build'],game_sha256=edition['game_sha256'],files=mapping,**compatibility))
    # This file diagnoses local differences. Only a separate, trusted copy of
    # the manifest can attest to the origin of a package.
    lines=[]
    for path in sorted(root.rglob('*')):
        if path==root/'package.sha256':continue
        if path.is_symlink() or path.is_junction() or not path.resolve().is_relative_to(root.resolve()):
            raise ValueError('Linked package path')
        if path.is_file():
            lines.append(sha(path.read_bytes())+'  '+path.relative_to(root).as_posix())
    (root/'package.sha256').write_bytes(('\n'.join(lines)+'\n').encode())

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--version',help='Set the release label in both descriptors and edition.json before sealing')
    args=parser.parse_args()
    seal(Path(__file__).resolve().parents[1],args.version)
