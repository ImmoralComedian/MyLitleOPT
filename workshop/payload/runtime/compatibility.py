"""Launch-time compatibility planning. Never guesses an RVA or catches a game fault.

Unknown binaries are admitted only by a closed-world fingerprint: unchanged PE
layout/shared bytes and separately attributed whole native functions. An ABI or
unclassified change disables the core. Installation failures are handled only
before the owned process is released, by discarding that process and replanning.
"""
from dataclasses import dataclass, field
import hashlib
import json
from pathlib import Path
from content import atomic, child, digest, read

SCHEMA = 1
MAX_ATTEMPTS = 3


class SegmentFailure(RuntimeError):
    def __init__(self, segment, cause):
        self.segment = segment
        super().__init__(str(cause))


def pe_layout(raw):
    import pefile
    with pefile.PE(data=raw, fast_load=True) as pe:
        # Header hash ignores only informational build time, checksum and the
        # Authenticode certificate pointer. All addresses and sizes stay pinned.
        header = bytearray(raw[:pe.OPTIONAL_HEADER.SizeOfHeaders])
        for offset, size in [(pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp'), 4),
                             (pe.OPTIONAL_HEADER.get_field_absolute_offset('CheckSum'), 4),
                             (pe.OPTIONAL_HEADER.DATA_DIRECTORY[4].get_file_offset(), 8)]:
            header[offset:offset+size] = bytes(size)
        if pe.FILE_HEADER.Machine != 0x8664 or pe.OPTIONAL_HEADER.Magic != 0x20b:
            raise ValueError('Windows x64 PE required')
        sections = []
        end = len(header)
        for section in pe.sections:
            start, size = section.PointerToRawData, section.SizeOfRawData
            if size and (start < end or start+size > len(raw)):
                raise ValueError('Truncated or overlapping PE section')
            if size: end = start+size
            sections.append(dict(name=section.Name.rstrip(b'\0').decode('ascii'),
                                 start=start, size=size, rva=section.VirtualAddress,
                                 virtual_size=section.Misc_VirtualSize,
                                 flags=section.Characteristics))
        return dict(header=digest(header), image_size=pe.OPTIONAL_HEADER.SizeOfImage,
                    sections=sections)


EXCLUDED178=('_marker','combat_core')
BLOCKED178=EXCLUDED178+('paragon174','shroud174')


def profile178(raw,policy):
    """Match only the reviewed full image, original layout and independent
    dependency contract. No fallback to a version string or a patch pattern."""
    proof=policy.get('variant178')
    if not isinstance(proof,dict) or proof.get('sha256')!=digest(raw):
        return 'unlisted'
    try:
        if (type(raw) is not bytes or type(proof['schema']) is not int or proof['schema']!=2
                or proof['baseline']!=policy['baseline'] or proof['baseline']==proof['sha256']
                or type(proof['len']) is not int or proof['len']!=len(raw)
                or proof['excluded']!=list(EXCLUDED178) or pe_layout(raw)!=policy['layout']):
            return 'incompatible'
        nodes=policy['nodes']
        dependencies={k:[v['kind'],sorted(v['requires']),v.get('binding')] for k,v in nodes.items()}
        if digest(json.dumps(dependencies,sort_keys=True).encode())!=proof['dependencies']:
            return 'incompatible'
        abi=proof['abi']
        if (abi['changed']!=4 or abi['overlap']!=0 or abi['remaining_reachable']<=0
                or not all(abi[k] is True for k in ('shared_data','unwind','no_new_external_targets',
                    'no_new_stores','unchanged_frame','unchanged_entry'))):
            return 'incompatible'
        text,=[s for s in policy['layout']['sections'] if s['name']=='.text']
        start=text['start'];end=start+text['size']
        if not (0<start<end<=len(raw)) or not text['flags']&0x20000000:
            return 'incompatible'
        if digest(raw[:start]+raw[end:])!=proof['outside']:
            return 'incompatible'
        return 'reviewed'
    except (ValueError,TypeError,KeyError,AttributeError,IndexError,OverflowError):
        return 'incompatible'
    except Exception:
        # Malformed PE files are refused before any launch.
        return 'incompatible'


def _individual178(raw,policy):
    """Keep every original owned region exact. Compare every differing shared
    region with the separately audited complete fingerprint. No wildcards."""
    expected=policy['variant178']['regions']
    if type(expected)!=dict or len(expected)!=3:return False
    matched=set()
    for row in policy['regions']:
        start=row['start'];end=start+row['size']
        if not (0<=start<end<=len(raw)):return False
        actual=digest(raw[start:end])
        if actual==row['sha256']:continue
        if row['owners'] or row['sha256'] in matched or expected.get(row['sha256'])!=actual:
            return False
        matched.add(row['sha256'])
    return matched==set(expected)


def _read178(runtime,policy,raw):
    info=policy.get('variant178')
    if not isinstance(info,dict) or len(raw)!=info.get('len'):
        return
    try:
        file=child(runtime,'variant178.json')
        if file!=runtime/'variant178.json' or file.stat().st_size>4194304:return
        data=file.read_bytes()
        if digest(data)!=info['contract']:return
        proof=json.loads(data)
        if any(proof[k]!=info[k] for k in ('baseline','schema','sha256','len')):return
        policy['variant178']=proof
    except (OSError,ValueError,TypeError,KeyError,RuntimeError):
        return


def verify_image(raw, policy, *, runtime=None):
    """Returns blocked native nodes; an unknown image is never executed here."""
    actual=digest(raw)
    if actual == policy['baseline']:
        return {}, 'exact'
    if policy.get('variant178',{}).get('sha256')==actual:
        if runtime is not None:_read178(runtime,policy,raw)
        verdict=profile178(raw,policy)
        if verdict!='unlisted':
            if verdict=='reviewed':
                try:
                    if _individual178(raw,policy):
                        return {name:'Not compatible with this reviewed executable' for name in EXCLUDED178}, 'reviewed'
                except (KeyError,TypeError,IndexError,ValueError):
                    pass
            return {'_core':'Reported variant failed the protected image checks'},'unsupported'
    try:
        if pe_layout(raw) != policy['layout']:
            return {'_core': 'PE layout/headers changed'}, 'unsupported'
    except Exception as error:
        return {'_core': 'Invalid PE: '+str(error)}, 'unsupported'
    failed = {}
    for region in policy['regions']:
        start, size = region['start'], region['size']
        if digest(raw[start:start+size]) == region['sha256']:
            continue
        owners = region['owners']
        if not owners:
            return {'_core': 'Shared or unclassified image changed at '+hex(start)}, 'unsupported'
        for owner in owners:
            failed.setdefault(owner, 'Native function changed at '+hex(region['rva']))
    return failed, 'selective' if failed else 'image_equivalent'


@dataclass
class Plan:
    policy: dict
    game_hash: str
    image_mode: str
    disabled: dict = field(default_factory=dict)
    attempts: list = field(default_factory=list)
    package_build: str = ''
    package_version: str = ''

    def disable(self, name, reason):
        if name not in self.policy['nodes']:
            name, reason = '_core', 'Unattributed startup failure: '+str(reason)
        self.disabled.setdefault(name, str(reason))
        self.propagate()

    def propagate(self):
        while True:
            old = len(self.disabled)
            for name, row in self.policy['nodes'].items():
                missing = [d for d in row['requires'] if d in self.disabled]
                if missing:
                    self.disabled.setdefault(name, 'Dependency unavailable: '+', '.join(missing))
            if len(self.disabled) == old: break

    def enabled(self, name):
        return name in self.policy['nodes'] and name not in self.disabled

    def data_allowed(self, path):
        return self.enabled(self.policy['content'][path])

    def build178(self,base):
        if self.policy['baseline']!=base:return False
        if self.image_mode=='exact':return self.game_hash==base
        proof=self.policy.get('variant178') or {}
        return (self.image_mode=='reviewed' and getattr(self,'verified178',None)==self.game_hash
                and all(k in self.disabled for k in BLOCKED178)
                and proof.get('baseline')==base and self.game_hash==proof.get('sha256') and self.game_hash!=base)

    def file_group177(self,name):
        # A local rejection in an unrelated function must not suppress a
        # data transform. All source and output hashes are also checked in
        # the transform itself. This is never consulted for native admission.
        if self.image_mode not in ('selective','image_equivalent','reviewed') or not self.enabled('_core'):
            return False
        if name not in ('living_standard1741','ai_deficit175','paragon174','shroud174'):
            return False
        node=self.policy['nodes'][name]
        return (self.enabled(name) and node['kind']=='content' and bool(node['files']) and
                name not in self.input_failures177 and all(self.enabled(k) for k in node['requires']))

    @property
    def population_supported(self):
        return self.enabled('population_schedule') and self.enabled('scripts_population')

    def report(self):
        portable=getattr(self,'portable177',None)
        if self.enabled('_core'):
            mode=self.image_mode
        elif portable and portable.get('active'):
            mode='data_only'
        elif portable and portable.get('pending'):
            mode='awaiting_consent'
        else:
            mode='off'
        summary=dict(mode=mode,executable=self.game_hash[:12],expected=self.policy['baseline'][:12],
                     native_eligible=sum(1 for name,node in self.policy['nodes'].items()
                                         if node['kind']=='native' and self.enabled(name)),
                     data_groups=len(portable.get('active',())) if portable else 0,
                     first_failures=[k for k,v in self.disabled.items()
                                     if not v.startswith('Dependency unavailable:') and v not in
                                     ('MyLitleOPT startup choice','Disabled by mylitleopt_playset.json',
                                      '163 retains physical orbital stations','160 retains physical stations',
                                      'accelerated space combat off')])
        variant=self.policy.get('variant178',{})
        if self.game_hash==variant.get('sha256'):
            summary['profile178']='report_match_verified' if self.build178(self.policy['baseline']) else 'report_match_rejected'
            if summary['profile178']=='report_match_verified':
                summary['variant_exclusions']=list(BLOCKED178)
                summary['indicator']='settings' if self.enabled('settings167') else 'report'
        return dict(schema=SCHEMA, game_sha256=self.game_hash, image_mode=self.image_mode,
                    summary177=summary,portable177=portable,
                    package_build=self.package_build,package_version=self.package_version,
                    baseline=self.policy['baseline'], disabled=self.disabled,
                    enabled=[n for n in self.policy['nodes'] if self.enabled(n)],
                    attempts=self.attempts, population_supported=self.population_supported,
                    compatibility_checks='launch_only', telemetry=False, playset166=getattr(self,'options166',None))

    def save(self, profile):
        atomic(profile/'mylitleopt_compatibility.json',
               (json.dumps(self.report(), ensure_ascii=False, indent=2)+'\n').encode())


def load_policy(runtime, edition):
    raw = (runtime/'compatibility.json').read_bytes()
    if digest(raw) != edition.get('compatibility_sha256'):
        raise ValueError('Compatibility catalog damaged; run Repair.cmd')
    policy = json.loads(raw)
    if policy.get('schema') != SCHEMA or policy['baseline'] != edition['game_sha256']:
        raise ValueError('Unsupported compatibility catalog')
    nodes = policy['nodes']
    if set(edition['adapters']) != {n for n, r in nodes.items() if r['kind']=='native'}:
        raise ValueError('Every native segment must have a compatibility contract')
    # Dependencies may form deliberate atomic groups. Unknown references cannot.
    for row in nodes.values():
        if any(n not in nodes for n in row['requires']):
            raise ValueError('Unknown compatibility dependency')
    # Catalog mistakes may never turn an uncovered part of the image into an
    # implicitly compatible region. Only the non-executable resource section is
    # deliberately excluded; every other file-backed section is fully covered.
    remaining=list(policy['regions'])
    for section in policy['layout']['sections']:
        if not section['size'] or section['name']=='.rsrc':continue
        cursor=section['start'];end=cursor+section['size']
        while cursor<end:
            if not remaining:raise ValueError('Incomplete image contract')
            region=remaining.pop(0)
            if region['start']!=cursor or region['size']<=0 or cursor+region['size']>end:
                raise ValueError('Invalid image contract coverage')
            if any(n not in nodes for n in region['owners']):raise ValueError('Unknown image owner')
            cursor+=region['size']
    if remaining:raise ValueError('Excess image contract regions')
    actual = {f.relative_to(runtime/'data').as_posix() for f in (runtime/'data').rglob('*') if f.is_file()}
    overrides = {r['path'] for r in read(runtime/'overrides.json')}
    if (actual | overrides) - set(policy['content']):
        raise ValueError('Every content file must have a compatibility contract')
    return policy



def _read_checks151(rows):
    # One boundary per root and worker, valid for this batch only. Still
    # resolve every individual target, including intermediate links.
    result = []
    roots = {}
    for root, name, expected, keep in rows:
        try:
            if root not in roots:
                roots[root] = root.resolve()
            data = child(root, name, boundary=roots[root]).read_bytes()
        except (OSError, ValueError, RuntimeError) as error:
            result.append((False, error))
            continue
        ok = digest(data) == expected
        result.append((ok, data if ok and keep else None))
    if any(root.resolve()!=boundary for root,boundary in roots.items()):
        raise ValueError('Verification directory changed during startup')
    return result


def _verify_files151(rows):
    # Duplicate requirements still get independent verdicts. Never coalesce
    # different expected hashes, roots or case-sensitive names. Retain bytes
    # only if at least one consumer needs them.
    rows = list(rows)
    needed = {}
    for root, name, expected, keep in rows:
        key = (root, name, expected)
        needed[key] = keep or needed.get(key, False)
    unique = [(*key, keep) for key, keep in needed.items()]
    proofs = dict(zip(needed, _batch177(unique), strict=True))
    result = []
    for root, name, expected, keep in rows:
        ok, value = proofs[(root, name, expected)]
        result.append((ok, value if keep or not ok else None))
    return result


def _batch177(rows):
    if len(rows) < 16:
        return _read_checks151(rows)
    try:
        from concurrent.futures import ThreadPoolExecutor
        width = (len(rows) + 3) // 4
        parts = [rows[i:i+width] for i in range(0, len(rows), width)]
        with ThreadPoolExecutor(max_workers=4, thread_name_prefix='mlopt_read') as pool:
            groups = list(pool.map(_read_checks151, parts))
        return [item for group in groups for item in group]
    except (ImportError, OSError, RuntimeError):
        # All workers joined. Nothing has been published. Repeat all reads.
        return _read_checks151(rows)


def _annual161_catalog(game):
    try:
        folder=Path(game)/'common/strategic_resources'
        if folder.resolve()!=folder or folder.is_symlink() or folder.is_junction():return False
        path=folder/'00_strategic_resources.txt'
        return (list(folder.iterdir())==[path] and path.resolve()==path and path.is_file() and
                digest(path.read_bytes())=='200ce4abfcfaf02509409441bc6116607fb56617c16dd7856ade856c622c6d41')
    except (OSError,ValueError,RuntimeError):return False

def plan(runtime, edition, raw, game):
    policy = load_policy(runtime, edition)
    disabled, mode = verify_image(raw, policy,runtime=runtime)
    verified = policy['baseline'] if type(raw) is bytes and mode == 'exact' else digest(raw)
    result = Plan(policy, verified, mode, disabled)
    if mode=='reviewed':result.verified178=verified
    result.input_failures177=set()
    requests, owners = [], []
    result.package_build=edition['build'];result.package_version=edition['version']
    if not _annual161_catalog(game):
        result.disable('production160','Annual AI production needs the verified base resource catalog')
    # One immutable input for this admission pass. Validate each adapter's
    # own binding separately and load a fresh manifest on every new plan.
    try:
        bindings = read(runtime/'system_bindings460.json')
    except (OSError, ValueError):
        bindings = {}
    if not isinstance(bindings, dict):
        bindings = {}
    for name, row in policy['nodes'].items():
        if row.get('kind') == 'native':
            try:
                record = bindings[name]
                actual = digest(json.dumps(record, sort_keys=True).encode())
            except (OSError, ValueError, KeyError): actual = None
            if actual != row['binding']:
                result.disabled.setdefault(name, 'Missing or changed lifetime binding')
        for path, expected in row['files'].items():
            requests.append((runtime, path, expected, False))
            owners.append((name, 'Missing or changed mod file: '+path))
        for path, expected in row.get('game_files', {}).items():
            requests.append((game, path, expected, False))
            owners.append((name, 'Changed game content: '+path))
    for (name, reason), (ok, _) in zip(owners, _verify_files151(requests), strict=True):
        if not ok:
            result.input_failures177.add(name)
            result.disabled.setdefault(name, reason)
    result.propagate()
    return result


def check_launch_file(game, result):
    if not result.enabled('_core'):
        raise ValueError('Native startup not admitted')
    if result.image_mode=='reviewed' and not result.build178(result.policy['baseline']):
        raise ValueError('Variant approval expired')
    with Path(game).open('rb') as current:
        fresh = hashlib.file_digest(current, 'sha256').hexdigest()
    if result.enabled('production160') and not _annual161_catalog(Path(game).parent):
        raise SegmentFailure('production160','Resource catalog changed before startup')
    if fresh != result.game_hash:
        raise ValueError('Game changed after preflight; launch again')


def run_attempts(result, attempt, report):
    """Only an attributed PRE-RESUME failure can cause a new owned process.

    attempt must dispose its gated process before raising SegmentFailure. A
    simulation crash/exit must return normally or propagate, never retry here.
    """
    for index in range(MAX_ATTEMPTS):
        report()
        try:
            return attempt(result)
        except SegmentFailure as error:
            result.attempts.append(dict(attempt=index+1, segment=error.segment, reason=str(error)))
            result.disable(error.segment, 'Startup rejected: '+str(error))
            report()
    raise RuntimeError('Startup compatibility retries exhausted; see mylitleopt_compatibility.json')
