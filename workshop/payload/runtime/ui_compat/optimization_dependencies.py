"""Required dependency check for the tested Better Performance release."""
import hashlib,re
from . import root183

BETTER="2475302050"
CORE="2466607238"
SOURCE='events/PF_evts_CORE.txt'
SOURCE_SHA256='c339cd70d0d1f976eccb41413728af2d0812fff6024e0bdb03b8e27dad7ab6e3'

class MissingOptimizationDependency(ValueError):
    pass

def digest(raw):return hashlib.sha256(raw).hexdigest()

def language(profile):
    from setup_notice import game_language
    return game_language(profile)

def require_framework(profile,rows):
    active={r['id']:r for r in rows if r.get('id') in (BETTER,CORE)}
    if BETTER not in active:return
    better=active[BETTER]
    if root183(better) is None:return
    source=root183(better)/SOURCE
    if not source.is_file() or digest(source.read_bytes())!=SOURCE_SHA256:return
    core=active.get(CORE)
    if core and root183(core) is not None and (root183(core)/'common/scripted_triggers/FW_triggers_CORE.txt').is_file():return
    if language(profile)=='l_russian':
        message=('Better Performance & Utilities требует ! Core Framework of Kasako.\n\n'
                 'Включите Core Framework в том же наборе модов, перед Better Performance. '
                 'Если его нет, установите обязательную зависимость со страницы Better Performance в Workshop.\n\n'
                 'MyLitleOPT оставьте последним в наборе. Игра не запущена; переустановка MyLitleOPT не требуется.')
    else:
        message=('Better Performance & Utilities requires ! Core Framework of Kasako.\n\n'
                 'Enable Core Framework in the same playset before Better Performance. '
                 'If missing, install the required item from the Better Performance Workshop page.\n\n'
                 'Keep MyLitleOPT last in the playset. The game has not started; MyLitleOPT does not need reinstalling.')
    raise MissingOptimizationDependency(message)

