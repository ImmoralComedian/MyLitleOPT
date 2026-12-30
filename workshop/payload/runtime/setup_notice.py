"""Localized setup/recovery notices; automatic update code never downloads files."""
import ctypes
import re


# The launcher changes pdx_settings before the game rewrites the legacy file.
# Select one language for every dynamic field, including the first launch.
_LANGUAGE_RULES = (('pdx_settings.txt', '(?m)(?:^|[{])[ \\t]*"?language"?\\s*=\\s*\\{[^{}#]{0,1024}?\\bvalue"?\\s*=\\s*"(l_[a-z_]+)"'), ('settings.txt', '(?m)^[ \\t]*"?language"?\\s*=\\s*"(l_[a-z_]+)"'))
_GAME_LANGUAGES = ('l_english', 'l_russian', 'l_french', 'l_german', 'l_spanish', 'l_braz_por', 'l_japanese', 'l_korean', 'l_polish', 'l_simp_chinese')

def language_selection(profile):
    for name, pattern in _LANGUAGE_RULES:
        path = profile / name
        try:
            if path.is_symlink() or path.stat().st_size > 1048576:
                continue
            text = path.read_text(encoding='utf-8-sig')
        except (OSError, UnicodeError):
            continue
        match = re.search(pattern, text)
        if match:
            return (match[1] if match[1] in _GAME_LANGUAGES else 'l_english'), name
    return 'l_english', 'default'

def game_language(profile):
    return language_selection(profile)[0]


# Fixed locale ids and byte digests. Never execute strings or use caller-provided paths.
_TRANSLATIONS175={'simp_chinese': 'c1c0ddcc60e8c19bf8a3e52490961931580df112aa8696325fceca8ac8c05e00', 'german': 'b240bd62edbc83573c55f8948b2603c04776453140c4ff6d1825d5bc129a9afa', 'french': '30b83cb24d8253854306065013cf5730e79484669063ba2b16d1f35725d4f2fd', 'spanish': 'a2f0faf881451f94a819abae492ca4e46adb396a988dd3424a1f3d5d28e13790', 'braz_por': 'f06d9deb07ac2aac798d38c7744182602b09c01de10873cb8366e35915ab436e', 'japanese': '9aafda0ea8b1cccaf798d515e5715f6fae6e97f7600619a9d577c99cc33c5c7c', 'korean': '601a4e14e27b31fe21804e3065e2849d39561f66bf0fb29221e0af0a6444f833', 'polish': '7e38260a1b65ed90f2a4cd4611ce215daa30f0d3e77bc1dea75ccca1ba59e710'}
def translation175(lang):
    from pathlib import Path
    from hashlib import sha256
    import json
    if lang not in _TRANSLATIONS175:return {}
    try:
        p=Path(__file__).resolve().parent/'locales175'/(lang+'.json')
        if p.resolve()!=p or not p.is_file():return {}
        with p.open('rb') as f:raw=f.read(196609)
        if len(raw)>196608 or sha256(raw).hexdigest()!=_TRANSLATIONS175[lang]:return {}
        return json.loads(raw)
    except (OSError,ValueError,RuntimeError):
        return {}


def notice(profile, reason, installed, available):
    block=translation175(game_language(profile)[2:])
    if block:
        a=block['setup']
        if reason=='update_required':
            return 'MyLitleOPT · '+a[7],str(installed.get('version','?'))+' → '+str(available.get('version','?'))+'\n\n'+re.sub('§[A-Za-z!]','',' '.join(a[2:5]))
        if reason=='update_failed':return 'MyLitleOPT',a[8]+'\n\nmylitleopt_runtime.json'
        if reason=='unsupported_game':return 'MyLitleOPT',a[9]
    ru = game_language(profile) == 'l_russian'
    if reason == 'update_required':
        if ru:
            title = 'MyLitleOPT — обновите компоненты'
            message = ('Пакет MyLitleOPT обновлён или изменён. Компоненты в папке игры нужно обновить.\n\n'
                       'Установлено: {old}\nВ выбранном моде: {new}\n\n'
                       'В лаунчере откройте меню MyLitleOPT → «Показать в папке». '
                       'Закройте лаунчер и повторно запустите Install.cmd из открытой папки. '
                       'Предварительное удаление не требуется.\n\n'
                       'После сообщения «Готово» запустите игру через Steam. '
                       'Оптимизации включатся, а рядом с версией появится (+MLOPT).')
        else:
            title = 'MyLitleOPT — update required'
            message = ('The MyLitleOPT package has been updated or changed. Its components in the game folder need updating.\n\n'
                       'Installed: {old}\nSelected mod: {new}\n\n'
                       'In the launcher, open the MyLitleOPT mod menu and choose Show in folder. '
                       'Close the launcher and run Install.cmd again from that folder. '
                       'You do not need to uninstall first.\n\n'
                       'After setup says Ready, start the game through Steam. '
                       'The optimizations will activate and (+MLOPT) will appear next to the version.')
    elif reason == 'update_failed':
        if ru:
            title='MyLitleOPT — обновление не выполнено'
            message=('Не удалось подготовить автоматическое обновление. Дождитесь окончания загрузки мода в Steam, '
                     'закройте лаунчер и запустите Install.cmd из папки обновлённого MyLitleOPT. '
                     'Если повреждены установленные компоненты, используйте Repair.cmd.\n\n'
                     'Игра не запущена. Подробности: mylitleopt_runtime.json в профиле Stellaris.')
        else:
            title='MyLitleOPT — update failed'
            message=('The automatic update could not be prepared. Let Steam finish downloading the mod, '
                     'close the launcher and run Install.cmd from the updated MyLitleOPT folder. '
                     'Use Repair.cmd if installed components are damaged.\n\n'
                     'The game was not started. Details: mylitleopt_runtime.json in your Stellaris profile.')
    elif reason == 'unsupported_game':
        if ru:
            title = 'MyLitleOPT — версия игры не поддерживается'
            message = ('Этот пакет MyLitleOPT не соответствует установленному stellaris.exe. '
                       'Дождитесь сборки мода для вашей версии игры, затем запустите её Install.cmd.\n\n'
                       'Повторная установка текущего пакета не исправит несовместимость. '
                       'Для обычного запуска игры выключите MyLitleOPT в наборе модов.')
        else:
            title = 'MyLitleOPT — unsupported game version'
            message = ('This MyLitleOPT package does not match the installed stellaris.exe. '
                       'Wait for a mod release supporting your game version, then run its Install.cmd.\n\n'
                       'Reinstalling the current package will not fix this mismatch. '
                       'To start the game normally, disable MyLitleOPT in your playset.')
    else:
        raise ValueError('Unknown setup notice: ' + reason)
    return title, message.format(old=installed.get('version', '?'), new=available.get('version', '?'))


def show_notice(profile, reason, installed, available):
    title, message = notice(profile, reason, installed, available)
    ctypes.windll.user32.MessageBoxW(None, message, title, 0x40)
