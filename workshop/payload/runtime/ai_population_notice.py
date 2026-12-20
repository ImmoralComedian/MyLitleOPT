"""Save-format notice when the user explicitly launches without MyLitleOPT.

No saves are inspected. The decision applies to this launch only.
"""
import ctypes
from setup_notice import game_language

def disabled_message(profile):
 if game_language(profile)=='l_russian':
  return ('MyLitleOPT — население в сохранениях',
   'MyLitleOPT выключен. Сохранения, в которых работала упрощённая экономика ИИ версии 122, '
   'нельзя безопасно продолжать без восстановления населения.\n\n'
   'Для каждой нужной партии включите мод, загрузите её за обычную империю и выполните в консоли:\n'
   'event mlopt122_recovery.1\n\n'
   'Дождитесь сообщения об успешном восстановлении и сохраните партию в НОВЫЙ файл. '
   'После этого можно выключить или удалить мод. Старые сохранения по-прежнему требуют мод. '
   'Repair.cmd восстанавливает файлы мода, а не население.\n\n'
   'Продолжить для новой партии, восстановленного сохранения или сохранения до версии 122?')
 return ('MyLitleOPT — saved population',
  'MyLitleOPT is disabled. Saves that used the version 122 abstract AI economy require '
  'population recovery before they can safely be continued without the mod.\n\n'
  'For each campaign you want to keep, enable the mod, load it as a regular empire, and run:\n'
  'event mlopt122_recovery.1\n\n'
  'Wait for successful recovery and save to a NEW file. You may then disable or uninstall '
  'the mod. Older saves still require it. Repair.cmd repairs mod files, not saved population.\n\n'
  'Continue for a new campaign, a recovered save, or a save made before version 122?')

def confirm_without_population_adapter(profile,compatibility=False):
 title,message=disabled_message(profile)
 if compatibility:
  if game_language(profile)=='l_russian':
   message=message.replace('MyLitleOPT выключен.',
    'Поддержка упрощённого населения MyLitleOPT отключена проверкой совместимости. '
    'Не открывайте старую преобразованную партию в этом режиме. '
    'Для восстановления нужен совместимый выпуск игры и мода. '
    'Причина записана в mylitleopt_compatibility.json.')
  else:
   message=message.replace('MyLitleOPT is disabled.',
    'MyLitleOPT population support failed compatibility checks. Do not load an '
    'unrecovered converted campaign in this mode. Recovery needs a compatible '
    'game/mod release. See mylitleopt_compatibility.json for the reason.')
 # Yes/No, warning, No selected. The launcher does not open or modify saves.
 return ctypes.windll.user32.MessageBoxW(None,message,title,0x134)==6
