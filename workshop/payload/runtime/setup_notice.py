"""Localized setup/recovery notices; automatic update code never downloads files."""
import ctypes
import re


def game_language(profile):
    patterns = (
        ('settings.txt', r'(?m)^\s*language\s*=\s*"(l_[a-z_]+)"'),
        ('pdx_settings.txt', r'"language"\s*=\s*\{\s*value\s*=\s*"(l_[a-z_]+)"'),
    )
    for name, pattern in patterns:
        try:
            text = (profile / name).read_text(encoding='utf-8-sig')
        except (OSError, UnicodeError):
            continue
        match = re.search(pattern, text)
        if match:
            return match[1]
    return 'l_english'


def notice(profile, reason, installed, available):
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
