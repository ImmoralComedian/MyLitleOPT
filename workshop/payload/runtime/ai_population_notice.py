"""Explain the population fallback for this launch. Never inspect a save or grant persistent consent."""
import ctypes
import re
from setup_notice import game_language, translation175


# Keep the action ahead of recovery instructions. A failed preflight says
# nothing about a particular campaign, including on a first installation.
_ACTIONS = {
    'english': (
        'AI population support is unavailable for this launch.',
        'Choose Yes for a new game, a save that never used MyLitleOPT population aggregation, or a successfully recovered copy. No recovery command is needed for these.',
        'Choose No if the save still uses aggregated populations or you are unsure. Do not load it now. Restore compatible game and mod versions first.'),
    'russian': (
        'Поддержка объединённого населения ИИ недоступна при этом запуске.',
        '«Да» — для новой партии, сохранения без объединения населения MyLitleOPT или успешно восстановленной копии. Команда восстановления для них не нужна.',
        '«Нет» — если в партии осталось объединённое население или вы не уверены. Не загружайте её сейчас. Сначала верните совместимые версии игры и мода.'),
    'german': (
        'Die KI-Bevölkerungsfunktion ist bei diesem Start nicht verfügbar.',
        'Ja für ein neues Spiel, einen Spielstand ohne Bevölkerungszusammenfassung durch MyLitleOPT oder eine erfolgreich wiederhergestellte Kopie. Dafür ist kein Befehl nötig.',
        'Nein bei noch zusammengefasster Bevölkerung oder im Zweifel. Den Spielstand jetzt nicht laden. Erst kompatible Spiel- und Modversionen verwenden.'),
    'french': (
        'La gestion de la population de l’IA est indisponible pour ce lancement.',
        'Oui pour une nouvelle partie, une sauvegarde sans regroupement de population par MyLitleOPT ou une copie restaurée avec succès. Aucune commande nécessaire.',
        'Non si la population est encore regroupée ou en cas de doute. Ne chargez pas cette sauvegarde. Rétablissez d’abord des versions compatibles du jeu et du mod.'),
    'spanish': (
        'La función de población de la IA no está disponible en este inicio.',
        'Elige Sí para una partida nueva, una que nunca usó la agrupación de población de MyLitleOPT o una copia restaurada correctamente. No hace falta ningún comando.',
        'Elige No si la población sigue agrupada o tienes dudas. No cargues la partida. Primero vuelve a usar versiones compatibles del juego y del mod.'),
    'braz_por': (
        'O recurso de população da IA está indisponível nesta inicialização.',
        'Escolha Sim para uma partida nova, uma que nunca usou o agrupamento de população do MyLitleOPT ou uma cópia recuperada com sucesso. Não é preciso usar comandos.',
        'Escolha Não se a população ainda estiver agrupada ou se tiver dúvidas. Não carregue a partida agora. Primeiro use versões compatíveis do jogo e do mod.'),
    'polish': (
        'Obsługa populacji SI jest niedostępna przy tym uruchomieniu.',
        'Wybierz Tak dla nowej gry, zapisu bez scalania populacji przez MyLitleOPT lub pomyślnie odtworzonej kopii. Polecenie przywracania nie jest wtedy potrzebne.',
        'Wybierz Nie, jeśli populacja nadal jest scalona lub masz wątpliwości. Nie wczytuj zapisu. Najpierw przywróć zgodne wersje gry i moda.'),
    'simp_chinese': (
        '本次启动无法使用 AI 人口合并功能。',
        '新游戏、从未使用 MyLitleOPT 合并人口的存档或已成功恢复的副本，请选“是”。这些情况无需运行恢复命令。',
        '如果人口仍处于合并状态，或者你无法确定，请选“否”。现在不要载入该存档。请先恢复兼容的游戏和模组版本。'),
    'japanese': (
        '今回はAIの人口統合機能を利用できません。',
        '新規ゲーム、MyLitleOPTで人口を統合したことがないセーブ、または復元に成功したコピーなら「はい」。復元コマンドは不要です。',
        '人口が統合されたままの場合や不明な場合は「いいえ」。今はロードせず、先に互換性のあるゲームとMODのバージョンに戻してください。'),
    'korean': (
        '이번 실행에서는 AI 인구 통합 기능을 사용할 수 없습니다.',
        '새 게임, MyLitleOPT로 인구를 통합한 적이 없는 저장 파일 또는 복구에 성공한 사본은 “예”를 선택하세요. 복구 명령이 필요 없습니다.',
        '인구가 여전히 통합된 상태이거나 확실하지 않으면 “아니요”를 선택하세요. 지금은 불러오지 말고 먼저 호환되는 게임과 모드 버전을 사용하세요.'),
}

# An ordered set of short causes. The full report remains local. Only stable
# identifiers supplied by our own preflight are shown, never exception strings.
_CAUSES = {
    'english': ('Another mod conflicts with the recovery scripts.', 'Stellaris build mismatch.', 'A Stellaris file has changed or is missing.', 'A mod file is missing or changed. Check the installation.', 'Compatibility check failed.'),
    'russian': ('Другой мод конфликтует со сценариями восстановления.', 'Несовместимая сборка Stellaris.', 'Файл Stellaris изменён или отсутствует.', 'Файл мода изменён или отсутствует. Проверьте установку.', 'Проверка совместимости не пройдена.'),
    'german': ('Eine andere Mod überschreibt Wiederherstellungsskripte.', 'Inkompatible Stellaris-Version.', 'Eine Spieldatei fehlt oder wurde geändert.', 'Eine Moddatei fehlt oder wurde geändert. Installation prüfen.', 'Kompatibilitätsprüfung fehlgeschlagen.'),
    'french': ('Un autre mod entre en conflit avec les scripts de restauration.', 'Version de Stellaris incompatible.', 'Fichier du jeu absent ou modifié.', 'Fichier du mod absent ou modifié. Vérifiez l’installation.', 'Échec du contrôle de compatibilité.'),
    'spanish': ('Otro mod interfiere con los scripts de recuperación.', 'Versión de Stellaris incompatible.', 'Falta un archivo del juego o se ha modificado.', 'Falta un archivo del mod o se ha modificado. Revisa la instalación.', 'Falló la comprobación de compatibilidad.'),
    'braz_por': ('Outro mod interfere nos scripts de recuperação.', 'Versão incompatível do Stellaris.', 'Arquivo do jogo ausente ou alterado.', 'Arquivo do mod ausente ou alterado. Verifique a instalação.', 'Falha na verificação de compatibilidade.'),
    'polish': ('Inny mod koliduje ze skryptami przywracania.', 'Niezgodna wersja Stellaris.', 'Brak pliku gry lub plik został zmieniony.', 'Brak pliku moda lub plik został zmieniony. Sprawdź instalację.', 'Kontrola zgodności nie powiodła się.'),
    'simp_chinese': ('其他模组与恢复脚本冲突。', 'Stellaris 版本不兼容。', '游戏文件缺失或已更改。', '模组文件缺失或已更改。请检查安装。', '兼容性检查失败。'),
    'japanese': ('他のMODが復元スクリプトと競合しています。', 'Stellarisのバージョンが非対応です。', 'ゲームファイルが不足または変更されています。', 'MODファイルが不足または変更されています。インストールを確認してください。', '互換性チェックに失敗しました。'),
    'korean': ('다른 모드가 복구 스크립트와 충돌합니다.', '지원되지 않는 Stellaris 버전입니다.', '게임 파일이 없거나 변경되었습니다.', '모드 파일이 없거나 변경되었습니다. 설치 상태를 확인하세요.', '호환성 검사에 실패했습니다.'),
}


# No adapter can run when _core is unavailable. In particular a recovery
# command cannot work in that session. Point to the offline instructions.
_CORE_OFF = {
    'english': (
        'Disabled for this launch',
        'Yes starts Stellaris without MyLitleOPT. No cancels the launch. The +MLOPT marker and Optimization tab will be missing even on Light.',
        'Your copy of stellaris.exe differs from the supported build.'),
    'russian': (
        'Мод отключён при этом запуске',
        '«Да» запустит Stellaris без MyLitleOPT. «Нет» отменит запуск. Даже на «Лайте» не будет метки +MLOPT и вкладки «Оптимизация».',
        'Ваш файл stellaris.exe отличается от поддерживаемой сборки.'),
    'german': (
        'Mod für diesen Start deaktiviert',
        'Ja startet Stellaris ohne MyLitleOPT. Nein bricht den Start ab. Auch mit Light fehlen die Markierung +MLOPT und der Reiter für die Optimierung.',
        'Ihre stellaris.exe weicht von der unterstützten Version ab.'),
    'french': (
        'Mod désactivé pour ce lancement',
        'Oui lance Stellaris sans MyLitleOPT. Non annule le lancement. Même en mode Light, la mention +MLOPT et l’onglet d’optimisation seront absents.',
        'Votre fichier stellaris.exe diffère de la version prise en charge.'),
    'spanish': (
        'Mod desactivado en este inicio',
        '«Sí» inicia Stellaris sin MyLitleOPT. «No» cancela el inicio. Incluso con Light, faltarán la marca +MLOPT y la pestaña de optimización.',
        'Tu archivo stellaris.exe difiere de la versión compatible.'),
    'braz_por': (
        'Mod desativado nesta inicialização',
        '“Sim” inicia Stellaris sem MyLitleOPT. “Não” cancela a inicialização. Mesmo no modo Light, a marca +MLOPT e a aba de otimização ficarão ausentes.',
        'Seu arquivo stellaris.exe difere da versão compatível.'),
    'polish': (
        'Mod wyłączony przy tym uruchomieniu',
        '„Tak” uruchomi Stellaris bez MyLitleOPT. „Nie” anuluje uruchomienie. Nawet przy ustawieniu Light zabraknie oznaczenia +MLOPT i karty optymalizacji.',
        'Plik stellaris.exe różni się od obsługiwanej wersji.'),
    'simp_chinese': (
        '本次启动已禁用模组',
        '选择“是”将启动 Stellaris，但不会加载 MyLitleOPT。选择“否”将取消启动。即使选择 Light，也不会显示 +MLOPT 标记和优化选项卡。',
        '你的 stellaris.exe 与支持的版本不同。'),
    'japanese': (
        '今回はMODが無効です',
        '「はい」で MyLitleOPT を使わずに Stellaris を起動します。「いいえ」で起動を中止します。Light でも +MLOPT の表示と最適化タブはありません。',
        'stellaris.exe が対応しているバージョンと異なります。'),
    'korean': (
        '이번 실행에서 모드가 비활성화됨',
        '“예”를 선택하면 MyLitleOPT 없이 Stellaris가 실행됩니다. “아니요”를 선택하면 실행을 취소합니다. Light에서도 +MLOPT 표시와 최적화 탭이 나타나지 않습니다.',
        'stellaris.exe 파일이 지원되는 빌드와 다릅니다.'),
}


_PROVIDER183 = {
    'english': 'Cannot check the contents of this mod in the current playset',
    'russian': 'Не удалось проверить содержимое мода в текущем наборе',
    'german': 'Der Inhalt dieser Mod im aktuellen Spielset konnte nicht geprüft werden',
    'french': 'Impossible de vérifier le contenu de ce mod dans la sélection actuelle',
    'spanish': 'No se ha podido comprobar el contenido de este mod en el conjunto actual',
    'braz_por': 'Não foi possível verificar o conteúdo deste mod no conjunto atual',
    'polish': 'Nie udało się sprawdzić zawartości tej modyfikacji w bieżącym zestawie',
    'simp_chinese': '无法检查当前模组集中此模组的内容',
    'japanese': '現在のプレイセットでこのMODの内容を確認できません',
    'korean': '현재 플레이 세트에서 이 모드의 내용을 확인할 수 없습니다',
}

def cause(disabled, lang):
    labels = _CAUSES[lang]
    for node in ('_core', 'scripts_population', 'population_schedule', 'population_reuse'):
        reason = disabled.get(node, '')
        if not reason or reason.startswith('Dependency unavailable:'):
            continue
        issue = re.match(r'Unverified mod provider (\(#[0-9]+(?:, Workshop [0-9]+)?\)) ', reason)
        if issue:
            return _PROVIDER183[lang] + ' ' + issue[1]
        if reason.startswith('Population recovery script conflict'):
            tag = re.match(r'Population recovery script conflict (\(#[0-9]+(?:, Workshop [0-9]+)?\)) ', reason)
            return labels[0] + (' ' + tag[1] if tag else '')
        if reason.startswith(('Invalid PE:', 'PE layout/headers changed', 'Shared or unclassified image changed')):
            return _CORE_OFF[lang][2] if node == '_core' else labels[1]
        if reason.startswith('Native function changed'):
            return labels[1]
        if reason.startswith('Changed game content:'):
            return labels[2]
        if reason.startswith('Missing or changed mod file:'):
            return labels[3]
        break
    return labels[4]


def disabled_message(profile, compatibility=False, disabled=None):
    lang = game_language(profile)[2:]
    loc = translation175(lang)
    if loc:
        title = loc['restore'][2]
        off, _, how, after = loc['setup'][10:14]
    elif lang == 'russian':
        title = 'Население в сохранениях'
        off = 'MyLitleOPT выключен.'
        how = ('Восстановление нужно только для преобразованных партий перед отключением мода. '
               'Включите совместимый MyLitleOPT, загрузите партию за обычную империю и введите в консоли')
        after = ('Дождитесь подтверждения и сохранитесь в НОВЫЙ файл. Старые копии всё ещё требуют мод. '
                 'Repair.cmd восстанавливает только файлы мода.')
    else:
        lang = 'english'
        title = 'Saved populations'
        off = 'MyLitleOPT is disabled.'
        how = ('Only converted saves need recovery before you disable the mod. Enable a compatible '
               'MyLitleOPT build, load the save as a regular empire and run this command in the console')
        after = ('Wait for confirmation and save to a NEW file. Older copies still need the mod. '
                 'Repair.cmd only repairs mod files.')
    unavailable, yes, no = _ACTIONS[lang]
    if compatibility and disabled and '_core' in disabled:
        title, outcome, _ = _CORE_OFF[lang]
        body = '\n\n'.join((cause(disabled, lang), outcome, yes, no,
                           'RECOVERY_122_RU_EN.txt\nmylitleopt_compatibility.json'))
        return 'MyLitleOPT — ' + title, body
    heading = off
    if compatibility:
        heading = unavailable + ' ' + cause(disabled or {}, lang) + '\n' + 'mylitleopt_compatibility.json'
    body = '\n\n'.join((heading, yes, no, how + '\nevent mlopt122_recovery.1', after))
    return 'MyLitleOPT — ' + title, body


def confirm_without_population_adapter(profile, compatibility=False, disabled=None):
    title, message = disabled_message(profile, compatibility, disabled)
    # Yes/No, warning, No selected. Closing or failure is never consent.
    return ctypes.windll.user32.MessageBoxW(None, message, title, 0x134) == 6


_DATA177 = {
    'english': ('Data only', 'This stellaris.exe differs from the tested build. Yes loads only the file changes checked for this playset ({0} groups). Single player only. Try a copy of your save. No cancels. Population recovery, the +MLOPT marker and the Optimization tab are unavailable. Change presets with Settings.cmd.'),
    'russian': ('Только файлы игры', 'Ваш stellaris.exe отличается от проверенного. «Да» подключит только проверенные для этого набора правки файлов. Доступно групп — {0}. Только одиночная игра. Используйте копию сохранения. «Нет» отменит запуск. Восстановление населения, метка +MLOPT и вкладка «Оптимизация» недоступны. Выбрать пресет можно через Settings.cmd.'),
    'german': ('Nur Daten', 'Diese stellaris.exe weicht vom getesteten Stand ab. Ja lädt nur geprüfte Dateiänderungen ({0} Gruppen). Nur Einzelspieler. Nutzen Sie eine Spielstandkopie. Nein bricht ab. Bevölkerungswiederherstellung, +MLOPT und Optimierungsreiter fehlen. Profile über Settings.cmd wechseln.'),
    'french': ('Données uniquement', 'Ce fichier stellaris.exe diffère de la version testée. Oui charge uniquement les modifications de fichiers vérifiées ({0} groupes). En solo, sur une copie de la sauvegarde. Non annule le lancement. Restauration de la population, +MLOPT et onglet d’optimisation indisponibles. Changez de profil avec Settings.cmd.'),
    'spanish': ('Solo datos', 'Tu stellaris.exe difiere de la versión probada. «Sí» carga solo los cambios de archivos verificados ({0} grupos). Solo para un jugador. Usa una copia de la partida. «No» cancela el inicio. La recuperación de población, +MLOPT y la pestaña de optimización no están disponibles. Cambia de perfil con Settings.cmd.'),
    'braz_por': ('Apenas dados', 'Seu stellaris.exe difere da versão testada. “Sim” carrega apenas as alterações de arquivos verificadas ({0} grupos). Jogue sozinho e use uma cópia da partida. “Não” cancela o início. A recuperação da população, +MLOPT e a aba de otimização estão indisponíveis. Troque o perfil com Settings.cmd.'),
    'polish': ('Tylko dane', 'Plik stellaris.exe różni się od testowanego. „Tak” wczyta tylko sprawdzone zmiany plików (liczba grup — {0}). Tylko dla jednego gracza. Użyj kopii zapisu. „Nie” anuluje uruchomienie. Odzyskiwanie populacji, +MLOPT i karta optymalizacji są niedostępne. Profile zmienisz przez Settings.cmd.'),
    'simp_chinese': ('仅加载数据', '当前 stellaris.exe 与测试版本不同。选择“是”仅加载已验证的文件改动（共 {0} 组）。仅限单人游戏，请使用存档副本。“否”将取消启动。无法恢复人口，也不会显示 +MLOPT 标记或优化选项卡。可通过 Settings.cmd 切换预设。'),
    'japanese': ('データのみ', 'stellaris.exe がテスト済みのものと異なります。「はい」で確認済みのファイル変更（{0} グループ）のみ読み込みます。シングルプレイ専用です。セーブのコピーを使用してください。「いいえ」で中止します。人口の復元、+MLOPT、最適化タブは使えません。プリセットは Settings.cmd で変更できます。'),
    'korean': ('데이터만 사용', 'stellaris.exe가 테스트한 빌드와 다릅니다. “예”를 선택하면 확인된 파일 변경 사항({0}개 그룹)만 적용합니다. 싱글 플레이 전용입니다. 저장 파일의 사본을 사용하세요. “아니요”로 취소합니다. 인구 복원, +MLOPT 표시, 최적화 탭은 사용할 수 없습니다. Settings.cmd에서 프리셋을 변경하세요.'),
}


def confirm_data177(profile, selection):
    lang = game_language(profile)[2:]
    if lang not in _DATA177:
        lang = 'english'
    title, prompt = _DATA177[lang]
    _, yes, no = _ACTIONS[lang]
    message = '\n\n'.join((prompt.format(len(selection['pending'])), yes, no,
                           'RECOVERY_122_RU_EN.txt\nmylitleopt_compatibility.json'))
    return ctypes.windll.user32.MessageBoxW(None, message, 'MyLitleOPT — ' + title, 0x134) == 6
