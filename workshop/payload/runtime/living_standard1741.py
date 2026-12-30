"""Keep default rights available without asking an absent species if it is robotic."""
from pathlib import Path
from hashlib import sha256
from ui_compat.selection import inventory, root183
from ui_compat.script import Block, Document

NAME = 'living_standard1741'
STANDARD = 'common/species_rights/living_standards/00_living_standards.txt'
TRIGGER = 'common/scripted_triggers/01_scripted_triggers_jobs.txt'
INPUTS = {
    STANDARD: '34ff30aceb2bc9df2e8ed5f86be2c469900f80d978b836f4d84e4a9213947453',
    TRIGGER: '16d9c487ed2f40a114ec70ac3b9eae18b285d6aad4a45b865ebbb0e5de458774',
}
OUTPUT = '36756e29f00bcab6fb19033837c40eb73d3c5f94d73502a60edbb72024cfda1a'


def guarded(raw):
    if sha256(raw).hexdigest() != INPUTS[STANDARD]:
        raise ValueError('Unverified living standards')
    text = raw.decode('utf-8')
    doc = Document(text)
    top = Block(doc, -1, len(doc.tokens))
    branch = top.child('living_standard_good').child('potential').child('OR')
    if (branch.child('AND').scalar('is_robotic_species') != 'yes' or
            branch.scalar('is_robotic_species') != 'no'):
        raise ValueError('Unexpected species conditions')
    # Preserve the existing OR, including full rights and individual machines.
    # No else branch. An unspecified species has no robot restriction of its own.
    inner = text[branch.start:branch.end].replace('\n', '\n\t')
    replacement = 'if = {\n\t\t\tlimit = { exists = this }\n\t\t\t' + inner + '\n\t\t}'
    result = (text[:branch.start] + replacement + text[branch.end:]).encode('utf-8')
    if sha256(result).hexdigest() != OUTPUT:
        raise ValueError('Unexpected living standards output')
    return result


def provides(folder, relative, key):
    # A mod may replace the whole file, or declare the same key in a different file.
    path = folder / relative
    if path.exists() or path.resolve() != path:
        return True
    if not path.parent.exists():
        return False
    for item in path.parent.iterdir():
        if item.suffix.lower() != '.txt':
            continue
        if item.resolve() != item or not item.is_file() or item.stat().st_size > 4194304:
            return True
        data = item.read_bytes()
        if key.encode() in data.lower():
            if key in {k.lower() for k in Document(data.decode('utf-8-sig')).top_keys()}:
                return True
    return False


def guard(profile, dest, game, plan):
    if (plan.image_mode != 'exact' and not getattr(plan, 'file_group177', lambda _: False)(NAME)) or not plan.enabled(NAME):
        return 'unverified game or segment'
    marker = dest / '.mlopt-owned'
    if (dest.parent != profile / '.mylitleopt-portable' or not dest.name.startswith('run-')
            or dest.resolve() != dest or marker.resolve() != marker
            or marker.read_text() != 'MyLitleOPT.Stellaris.Windows'):
        raise ValueError('Unowned rights destination')
    rows, ours = inventory(profile, dest)
    for row in rows:
        if row == ours:
            continue
        if root183(row) is None or not root183(row).is_dir():
            return 'opaque mod'
        doc = Document((profile / row['descriptor']).read_text('utf-8-sig'))
        if any(k.lower() == 'replace_path' for k, _, _ in Block(doc, -1, len(doc.tokens)).properties()):
            return 'external path replacement'
        if (provides(root183(row), STANDARD, 'living_standard_good') or
                provides(root183(row), TRIGGER, 'is_robotic_species')):
            return 'external rights or trigger provider'
    if any((dest / rel).exists() or (dest / rel).resolve() != dest / rel for rel in INPUTS):
        return 'already projected or linked'
    original = {}
    for rel, expected in INPUTS.items():
        path = game / rel
        if path.resolve() != path or not path.is_file() or path.stat().st_size > 1048576:
            return 'unsupported input'
        original[rel] = path.read_bytes()
        if sha256(original[rel]).hexdigest() != expected:
            return 'input changed'
    data = guarded(original[STANDARD])
    target = dest / STANDARD
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.resolve() != target:
        raise ValueError('Linked rights destination')
    with target.open('xb') as f:
        if f.write(data) != len(data):
            raise OSError('Incomplete living standards projection')
    if sha256(target.read_bytes()).hexdigest() != OUTPUT:
        raise ValueError('Living standards verification failed')
    return 'applied'
