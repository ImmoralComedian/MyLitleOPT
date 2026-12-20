"""Launch-only certificates. Keep providers, edits and content checks live.

A hit describes only syntax validity or the absence of requested language
keys. No game/mod text, positive translation, provider or generated file
is cached between launches. New input always uses the ordinary parser.
"""
from hashlib import sha256
import json
from pathlib import Path
from .script import Document

def digest(raw):
    return sha256(raw).hexdigest()


class _Edits:
    """Only for span edits that were never going to inspect syntax nodes."""
    __slots__ = ('text', 'edits')
    result = Document.result

    def __init__(self, text):
        self.text = text
        self.edits = []


class Index:
    def __init__(self, raw):
        if raw['schema'] != 1:
            raise ValueError('Unknown startup index')
        self.empty = frozenset(raw['no_matches'])
        self.scripts = frozenset(raw['syntax_ok'])
        self.keys = raw['keys']
        self.stats = dict(syntax_hits=0, syntax_fallbacks=0, locale_hits=0, locale_fallbacks=0)

    def validate(self, text):
        if digest(text.encode('utf-8')) in self.scripts:
            self.stats['syntax_hits'] += 1
            return _Edits(text)
        self.stats['syntax_fallbacks'] += 1
        return Document(text)

    def negative_filter(self, wanted):
        identity = digest(json.dumps(sorted(wanted), ensure_ascii=True, separators=(',', ':')).encode('ascii'))
        if identity != self.keys:
            return None

        def skip(raw):
            empty = digest(raw) in self.empty
            self.stats['locale_hits' if empty else 'locale_fallbacks'] += 1
            return empty
        return skip


def load(compatibility):
    directory = Path(__file__).parent
    files = compatibility.policy['nodes']['startup_index143']['files']
    data = (directory/'startup_index143.json').read_bytes()
    if digest(data) != files['ui_compat/startup_index143.json']:
        raise ValueError('Index changed since preflight')
    raw = json.loads(data)
    if (raw['parser'] != files['ui_compat/script.py'] or
            raw['proof'] != files['ui_compat/acot_localization_sources.json']):
        raise ValueError('Index belongs to another parser or translation set')
    result=Index(raw)
    proof=raw.get('top153')
    if (isinstance(proof,dict) and isinstance(proof.get('rows'),dict) and
            proof.get('consumer')==files.get('ui_compat/temporary_acot46.py')):
        result._offsets153=proof['rows']
    return result
