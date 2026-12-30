"""M112. Compile shorter logical groups in this run's private projection only.

The table contains verified byte offsets and checksums, never game text.
Sources are pinned independently. Unknown inputs and ownership leave the
original file in charge. The caller discards the projection after write errors.
"""
from pathlib import Path
from hashlib import sha256
from ui_compat.selection import inventory, root183
from ui_compat.script import Block, Document

NAME = 'combined_and'
RULES = {
    'common/scripted_triggers/00_scripted_triggers.txt': ['d098f6d4f0e727bc34e99c3778d3b0bf23510ddb03264f278c883553f9e22111', '0770274651f8e37a1d3542db23dce3cbe3371b607210a789da9c94b632bc9691', [[65036, 65039, 'NAND'], [65096, 65107, ' '], [65157, 65168, ' '], [65210, 65221, ' '], [66156, 66159, 'NAND'], [66202, 66213, ' ']], {'negative_or': 2, 'saved': 4}],
    'common/scripted_triggers/03_scripted_triggers_paragon.txt': ['3955b1116c071910ff5395c5b72769594d04f7109964aa5e71c83c65c3ff7f29', '368a593ffcee35c1ee46ad0267dff042be7c847931c3ea5d39173671a4cb6d67', [[5565, 5566, '{ OR = {'], [5611, 5624, ' '], [5666, 5679, ' '], [5726, 5739, ' '], [5782, 5795, ' '], [5842, 5855, ' '], [5896, 5897, '} }']], {'scope_or': 1, 'saved': 5}],
    'common/buildings/01_pop_assembly_buildings.txt': ['ed9c9353c9766e1d4c2f6bbdb406afd5200a77525b0f09b8915f99878a77d47a', 'cb4a5f426d00ae8d67ca95981a7b0b92bad91d63a486a7aac865ed17b84a92ea', [[14269, 14272, 'NAND'], [14308, 14322, ' '], [16686, 16689, 'NAND'], [16725, 16739, ' ']], {'negative_or': 2, 'saved': 2}],
    'common/buildings/02_government_buildings.txt': ['e509612cbbd6e7e8369c05caf8e456ea4fda7b7f18cf677a79812d2d1ade69d0', '963076d143b85622857041638a4b95732bff4e8a0f0a7d2818bb5faa60d3a9e6', [[13421, 13424, 'NOR'], [13458, 13469, ' '], [14725, 14728, 'NOR'], [14762, 14773, ' ']], {'negative_and': 2, 'saved': 2}],
    'common/buildings/03_resource_buildings.txt': ['1d0ab107cedb5be2c0de9bfadd9a2b44490bcdee7dc2af184df1580dc02592dc', '2989bc0e6021daab0b822170d9148fba218a99ef86d6ee81abd628aad7ee17ed', [[303, 306, 'NOR'], [340, 351, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/buildings/04_manufacturing_buildings.txt': ['48d9fb1613fd0c32b07c98399441f744464b72c0c902ab0c53749c348e69c44c', 'c218b6d4425068cdad996e3458b52dcf5d62159bf7194b38563b2dadbd6ebacc', [[4156, 4157, '{ OR = {'], [4176, 4265, ' '], [4327, 4328, '} }']], {'scope_or': 1, 'saved': 1}],
    'common/buildings/07_amenity_buildings.txt': ['0ed47d20a5cf1c9dc55a2111963cbec6ab39402aa2451087157eaf7d6be7e009', 'fae84cafc18d359381002799a4d61a2d8fade8f5f4ce20cdab20bbbfc28acdf1', [[1000, 1001, '{ OR = {'], [1040, 1054, ' '], [1090, 1091, '} }'], [2386, 2387, '{ OR = {'], [2426, 2440, ' '], [2476, 2477, '} }']], {'scope_or': 2, 'saved': 2}],
    'common/buildings/20_machine_age_buildings.txt': ['c4a69ae810da2c6e621285e777a0bc295cd099b8da0b43161cc9123f12b508e7', 'e438abbe8856a2859eac5abc1369a6c311de1f9db9f0ccec766bd42b9a3a017d', [[330, 333, 'NOR'], [367, 378, ' '], [1722, 1725, 'NOR'], [1759, 1770, ' '], [3108, 3111, 'NOR'], [3145, 3156, ' '], [48348, 48351, 'NOR'], [48385, 48396, ' ']], {'negative_and': 4, 'saved': 4}],
    'common/decisions/02_special_decisions.txt': ['7a523f1259c6e1aae349dbf62f269cb44ca7912e97e1c9890e4284da1d87ac67', '76fd53f57dcf886580146bd9de69918c3f03113fdbabb632049528206b1fe0d8', [[2922, 2925, 'NOR'], [2959, 2970, ' '], [4370, 4373, 'NOR'], [4404, 4415, ' '], [4445, 4456, ' '], [4485, 4496, ' '], [10240, 10243, 'NOR'], [10281, 10292, ' '], [32401, 32404, 'NOR'], [32441, 32452, ' '], [33615, 33618, 'NOR'], [33662, 33673, ' '], [34995, 34998, 'NOR'], [35041, 35052, ' '], [36368, 36371, 'NOR'], [36405, 36416, ' '], [36443, 36454, ' '], [36606, 36609, 'NOR'], [36649, 36660, ' ']], {'negative_and': 8, 'saved': 11}],
    'common/decisions/05_ancient_relics_decisions.txt': ['fe426d4404fbf8a05781d8394b850feab6ab888fd7d082f8f25ee915af44c231', '83a67de9cfef3113a4c96d95a2c4ce6b4c82164c3d0725c8dcbfd0850c9e3dde', [[1787, 1800, ' '], [4191, 4204, ' '], [9357, 9360, 'NOR'], [9398, 9409, ' ']], {'scope_and': 2, 'saved': 3, 'negative_and': 1}],
    'common/decisions/09_astral_planes_decisions.txt': ['2c7d1d4b5ba2452e6d62ff3708673261a13ebb6c0d634ea31d052991532e7699', '73dba2ad8f3e992a7d94e9512252f7d385af788aa7f35488f95a77453057fddf', [[778, 781, 'NOR'], [816, 827, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/decisions/12_machine_age_decisions.txt': ['4e0994da0f3e049eb35a6e695faaf03c7106f4d6e89f55f84a8405ce72f27eb9', '6f7e2dde110593b065542db4ec83cba5cff0c162d56585bd10de848eeeffdf73', [[3140, 3143, 'NOR'], [3186, 3197, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/technology/00_distant_stars_tech.txt': ['bb329a70817bc690eafff51b74103a72a3e2b7f78dfcb0483411e6e14c74b461', 'cac5e6c6942a54fe2e9693a1c4c61c68783ed383c9e334faa4e0edb4bacb7ad0', [[857, 860, 'NOR'], [909, 920, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/technology/00_eng_tech.txt': ['6e88cddf6dc08b369f559b111cb11a7ae9f3670dbd4e2cab24a624b938cb2abf', '8829e4e8b36d664f74dcf1f5be70a667b07877d4b7bd0d605f7c4cd2d2a34076', [[58977, 58980, 'NOR'], [59032, 59044, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/technology/00_synthetic_dawn_tech.txt': ['243c386a45e00f5d30ea5b23ba55d1905d0a828854f2c0dfc68b5f0bd2e5f446', '8f8512f598b0bf303ecd19b534bab2d85fac0f474c62b035b668325957b66c23', [[1009, 1012, 'NOR'], [1064, 1076, ' '], [1966, 1969, 'NOR'], [2021, 2033, ' '], [3679, 3682, 'NOR'], [3734, 3746, ' ']], {'negative_and': 3, 'saved': 3}],
    'common/scripted_effects/00_scripted_effects.txt': ['733bf7fdbf3a2d65edbbbebe18e37c2e9eb4772f3f8ac24df963f2017785afb9', '0df20b5b343c8e2dd14be8a6edd32f30449d45fff53deb850c85b10507901fb4', [[71253, 71256, 'NOR'], [71294, 71306, ' '], [145431, 145434, 'NOR'], [145467, 145479, ' ']], {'negative_and': 2, 'saved': 2}],
    'common/scripted_effects/01_start_of_game_effects.txt': ['2b50231fb58df610290a30b657972f29de825e28584a6ff100a5f621e5db91a8', 'eaf681c3f88c9375e759ef2ea59f8cb2a6d3923d8a83ab0c0129bed6f1b042d1', [[521, 524, 'NOR'], [564, 576, ' '], [1108, 1111, 'NOR'], [1151, 1164, ' '], [1550, 1553, 'NOR'], [1593, 1605, ' '], [2137, 2140, 'NOR'], [2180, 2192, ' '], [2591, 2594, 'NOR'], [2634, 2646, ' '], [3295, 3298, 'NOR'], [3338, 3350, ' ']], {'negative_and': 6, 'saved': 6}],
    'common/scripted_effects/cosmic_storms_scripted_effects.txt': ['21bc5e8c1e71bbe99b25b46a70aab4d56da9a8edc77cbf497bb9c9a2d73fcca5', 'c4cd0931b041479ba57bf26f8681aabface7f6e63ec1507ceece82e913cea5c6', [[21342, 21345, 'NOR'], [21378, 21390, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/scripted_effects/first_contact_dlc_effects.txt': ['d637466cc7ffc823878dc8790eb4c81857945be220faffb0a2307aa85293e934', '0d1ab43e58b88bab5fedd63b346980a27e61ef22f0a1a54e6572f38afee5674c', [[37140, 37146, ' '], [37193, 37194, ' '], [46013, 46019, ' '], [46073, 46074, ' ']], {'single': 2}],
    'common/scripted_effects/first_contact_effects.txt': ['a804aa1db3aa13020bd65e6581a4d870461e49703ef75273f3e086114e424c3e', '6c07f28fc64ce98e43df18d46284029d427b141b28a67fda916957ffd4168a82', [[24416, 24419, 'NOR'], [24489, 24502, ' ']], {'negative_and': 1, 'saved': 1}],
    'common/scripted_effects/galactic_community_effects.txt': ['7ee4c01ac47551a2397113c27d81e66d612516addfd24470a904881a2d778e0d', '08707c7f991ebbd2d10ea046fc5512a68dbd4a45d9a1c43a8bb3125f08f5df37', [[21288, 21291, 'NOR'], [21337, 21349, ' '], [22043, 22046, 'NOR'], [22092, 22104, ' ']], {'negative_and': 2, 'saved': 2}],
    'common/game_rules/00_rules.txt': ['78371a2bef2240c98ff51210a15ea427db1ecf318f5d049107cbd385b793173b', '4cc288e10054ada19f4f2e605850faaf551671c7cd6b015aa191a19bdbb05eef', [[62687, 62703, ' '], [81131, 81138, ' '], [81249, 81250, ' ']], {'scope_and': 1, 'saved': 1, 'single': 1}],
    'common/ascension_perks/00_ascension_perks.txt': ['18048b764b33e0f17ea38180ff3f8490698a1edea2e58b07dbecd5b143d60ffd', '08bbcbe390a7cbf07c4b4f70126a48f62d7448e148d68b0015ab8cc4b656a84a', [[8588, 8591, 'NAND'], [8630, 8644, ' ']], {'negative_or': 1, 'saved': 1}],
}
ALLOW = frozenset((' ', 'NOR', 'NAND', '{ OR = {', '} }'))

def digest(raw):
    return sha256(raw).hexdigest()

def compile180(raw, edits):
    out=[]
    prev=0
    for start,end,token in edits:
        if not (prev <= start < end <= len(raw) and token in ALLOW):
            raise ValueError('Unexpected boolean group edit')
        out.extend((raw[prev:start],token.encode('ascii'),b'\n'*raw[start:end].count(b'\n')))
        prev=end
    return b''.join((*out,raw[prev:]))

# Offline proof of non-overlapping top-level identifiers. Each SHA covers
# *all* external relative paths and file digests in that category, including
# duplicates. Never trust a Workshop ID, a version string or an mtime.
DISJOINT = {
    'common/decisions': ('9db3382671f385388e196dc65dacb8945bf360065f6adf5c0bffee9750006c23',
        ('common/decisions/05_ancient_relics_decisions.txt', 'common/decisions/09_astral_planes_decisions.txt', 'common/decisions/12_machine_age_decisions.txt')),
    'common/technology': ('9a8521209615b36705478370d42f2cd13219261373124348f521ebc484b91106',
        ('common/technology/00_distant_stars_tech.txt',)),
    'common/scripted_effects': ('b921f05e282f08ad3a82cd7a8eb1a4601aff395fdaf72acf01c0b614b0be8d22',
        ('common/scripted_effects/01_start_of_game_effects.txt', 'common/scripted_effects/cosmic_storms_scripted_effects.txt', 'common/scripted_effects/first_contact_dlc_effects.txt', 'common/scripted_effects/first_contact_effects.txt', 'common/scripted_effects/galactic_community_effects.txt'))
}

def certified180(directory,folders):
    import json
    pair=DISJOINT.get(directory.as_posix())
    if pair is None:return ()
    records=[]
    budget=8388608
    visits=0
    try:
        for folder in folders:
            root=folder/directory
            if root.resolve()!=root:return ()
            try:root.stat()
            except FileNotFoundError:continue
            stack=[root]
            while stack:
                for f in stack.pop().iterdir():
                    visits+=1
                    if visits>512 or f.is_symlink() or f.is_junction() or f.resolve()!=f:return ()
                    if f.is_dir():
                        stack.append(f)
                        continue
                    if not f.is_file():return ()
                    if f.suffix.casefold()!='.txt':continue
                    size=f.stat().st_size
                    if size>min(2097152,budget):return ()
                    with f.open('rb') as stream:raw=stream.read(size+1)
                    if len(raw)!=size:return ()
                    records.append((f.relative_to(root).as_posix().casefold(),digest(raw)))
                    budget-=size
        signature=digest(json.dumps(sorted(records),ensure_ascii=True,separators=(',',':')).encode('ascii'))
        return pair[1] if signature==pair[0] else ()
    except (OSError,ValueError,RuntimeError):
        return ()

def apply180(profile,dest,game,plan):
    if (not plan.enabled(NAME) or not plan.enabled('_core') or
        plan.image_mode not in ('exact','reviewed') or not plan.build178(plan.policy['baseline'])):
        return {'status':'unavailable'}
    marker=dest/'.mlopt-owned'
    if (dest.parent!=profile/'.mylitleopt-portable' or not dest.name.startswith('run-')
          or dest.resolve()!=dest or marker.resolve()!=marker
          or marker.read_text()!='MyLitleOPT.Stellaris.Windows'):
        raise ValueError('Unowned logic destination')
    rows,ours=inventory(profile,dest)
    folders=set()
    for row in rows:
        if row==ours:
            continue
        if root183(row) is None or not root183(row).is_dir():
            return {'status':'opaque provider'}
        doc=Document((profile/row['descriptor']).read_text('utf-8-sig'))
        if any(k.lower()=='replace_path' for k,_,_ in Block(doc,-1,len(doc.tokens)).properties()):
            return {'status':'replacement path'}
        folders.add(root183(row))
    # A same-name file is always a conflict. For other files in a foreign
    # category admit only the identified disjoint set. No foreign scripts run.
    blocked=set()
    certified=set()
    for directory in {Path(name).parent for name in RULES}:
        for folder in folders:
            probe=folder/directory
            try:
                if probe.resolve()!=probe:
                    blocked.add(directory)
                    break
                probe.stat()
            except FileNotFoundError:continue
            except (OSError,ValueError,RuntimeError):
                blocked.add(directory)
                break
            blocked.add(directory)
            certified.update(certified180(directory,folders))
            break
    pending=[]
    skipped={}
    for rel,(before,after,edits,metrics) in RULES.items():
        path=Path(rel)
        if path.is_absolute() or '..' in path.parts or path.parts[0]!='common' or path.suffix!='.txt':
            raise ValueError('Unreviewed common file')
        # M155 requires its input definitions to stay byte-identical.
        # Leave the entire file to this existing consumer, including on retry.
        if rel=='common/scripted_effects/00_scripted_effects.txt' and plan.enabled('ai_deficit175'):
            skipped[rel]='reserved for M155'
            continue
        if path.parent in blocked and rel not in certified:
            skipped[rel]='external category'
            continue
        origin=game/path
        target=dest/path
        if target.exists() or target.resolve()!=target:
            skipped[rel]='target reserved'
            continue
        if origin.resolve()!=origin or not origin.is_file() or origin.stat().st_size>1048576:
            skipped[rel]='unsupported source'
            continue
        raw=origin.read_bytes()
        if digest(raw)!=before:
            skipped[rel]='input changed'
            continue
        value=compile180(raw,edits)
        if digest(value)!=after:
            skipped[rel]='unexpected result'
            continue
        pending.append((target,value,rel,metrics))
    for target,value,rel,_ in pending:
        target.parent.mkdir(exist_ok=True,parents=True)
        if target.resolve()!=target:
            raise ValueError('Linked logic destination')
        with target.open('xb') as f:
            if f.write(value)!=len(value):
                raise OSError('Incomplete projected conditions')
        if digest(target.read_bytes())!=RULES[rel][1]:
            raise OSError('Logic round-trip mismatch')
    return dict(status='applied' if pending else 'no compatible files',
                applied={rel:metrics for _,_,rel,metrics in pending},skipped=skipped)
