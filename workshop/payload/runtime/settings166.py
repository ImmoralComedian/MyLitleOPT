"""Local console editor. No registry, game, launcher or Workshop writes."""
from pathlib import Path
import sys,json,ctypes,stat,tempfile
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT))
from content import DEFAULT_PRESET169,preset_preferences169,EXTRA169,PREF166,CHOICES166,preferences166,atomic,read,unique166
from setup_notice import game_language, translation175

PREVIOUS='e70ee57b67fe3373913da12f28e0bd6dfd994db873bb31b6bb727f4950f65bbc'

def transferable(p,ed):
    # Carry declarative preferences, never admission receipts. No load-time migration.
    move={}
    excluded=set()
    for file,names in ed['defaults1653']['settings'].items():
        path=p/file
        if path.parent!=p or not file.startswith('mylitleopt_') or not file.endswith('.json'):raise ValueError('Unsafe name')
        try:
            st=path.lstat()
            if (not stat.S_ISREG(st.st_mode) or st.st_size>512 or st.st_nlink!=1 or
                  getattr(st,'st_file_attributes',0)&stat.FILE_ATTRIBUTE_REPARSE_POINT):continue
            data=path.read_bytes()
            row=json.loads(data.decode('utf-8-sig'),object_pairs_hook=unique166)
            if (type(row)!=dict or set(row)!={'build','enable'} or row['build'] not in (PREVIOUS,'68d7d259414a0823e09a863488fc020cd53678120bb0d4d22dc6c95e3aa879d8',ed['build'])):continue
            enabled=row['enable']
            if enabled is False:excluded.update(names)
            elif file=='mylitleopt_planning153.json':
                if type(enabled)!=list or len(set(enabled))!=len(enabled) or not set(enabled)<=set(names):continue
                excluded.update(set(names)-set(enabled))
            elif enabled is not True:continue
            move[path]=data
        except (ValueError,OSError,TypeError,RecursionError): continue
    return move,excluded

def commit(p,ed,obj,before,move):
    if before!=json.dumps(preferences166(p),sort_keys=True):raise ValueError('Preferences changed. Reopen Settings.')
    if move and transferable(p,ed)[0]!=move:raise ValueError('Overrides changed. Reopen Settings.')
    backup=Path(tempfile.mkdtemp(prefix='MyLitleOPT-settings-backup-',dir=p)) if move else None
    if backup and (p/PREF166).exists(): (backup/PREF166).write_bytes((p/PREF166).read_bytes())
    # Save the new exclusions before removing old vetoes. A partial migration
    # may leave extra restrictions in place but cannot enable an excluded feature.
    atomic(p/PREF166,(json.dumps(obj,indent=2)+'\n').encode())
    if preferences166(p)!=obj:raise ValueError('Settings verification failed')
    if backup:
        print(backup)
        for path,data in move.items():
            if path.read_bytes()!=data:raise ValueError('Overrides changed. Check backup.')
            path.rename(backup/path.name)
            if (backup/path.name).read_bytes()!=data:raise ValueError('Backup verification failed')

LABELS=(
("План заказов верфей ИИ","AI shipyard orders"),
("План решений ИИ","AI decisions"),
("Пустые таблицы флотов","Empty fleet tables"),
("Таблицы рабочих мест","Job projection"),
("Январский аванс производства ИИ","AI January production advance"),
("Научные соглашения ИИ","AI research agreements"),
("Специализация колоний ИИ","AI colony designation"),
("Министры ИИ","AI ministers"),
("Станции ИИ","AI stations"),
("Отмена открытых событий","Open event cancellation"),
("Уклонение флотов ИИ","AI fleet evasion"),
("Индекс систем (нужны станции)","System index (requires stations)"),
("Доступ к системе","System access"),
("Текущие приказы","Current orders"),
("Лидеры и перевозимые армии","Ship leaders and transported armies"),
("Таймеры способностей","Ability cooldowns"),
("Прибытие к планетам","Planet arrivals"),
("Дипломатические очереди","Diplomatic queues"),
("Восстановление целых кораблей","Undamaged ship regeneration rates"))

LABELS169=LABELS+(('Кеш экономических оценок','Economic estimate cache'),('Ввод на максимальной скорости','Input at fastest speed'),('Полная видимость для ИИ','AI full visibility'))
def edit(obj,command):
    if command=='0': obj['allow_other_mods']=not obj['allow_other_mods']
    elif command in ('l','s0','h','r'):
        name={'l':'light','s0':'standard','h':'hard','r':DEFAULT_PRESET169}[command]
        fresh=preset_preferences169(name)
        obj.clear()
        obj.update(fresh)
    elif command in map(str,range(1,len(LABELS169)+1)):
        k=(*CHOICES166,*EXTRA169)[int(command)-1]
        if k in obj['disabled']: obj['disabled'].remove(k)
        else: obj['disabled'].append(k)
    else: raise ValueError('Unknown choice')

def documents():
    buf=ctypes.create_unicode_buffer(32768)
    if ctypes.windll.shell32.SHGetFolderPathW(None,5,None,0,buf)!=0: raise OSError('Windows Documents folder unavailable')
    return Path(buf.value)/'Paradox Interactive/Stellaris'

def main(p):
    if not p.is_dir():raise ValueError('Open Stellaris once to create its profile.')
    locale=game_language(p)
    language=0 if locale=='l_russian' else 1
    packet=translation175(locale[2:])
    aux={}
    if packet:
        a=packet['cli']
        words=packet['words']
        m=words['text']
        aux=dict(zip(['Single player · applies at next launch', 'Preset', 'L Light   S0 Standard   H Hard. Presets apply on launch.', ' 0  With other mods', '* Legacy files block this choice. Check their build.', 'M · import 165.3 and 166.0 choices. Saving moves the original overrides to a new backup folder.', 'Files to import', '+ allows preflight. Option 5 changes balance. Back up your campaign.', 'Number to toggle · S save · R reset · Q cancel > ', 'Settings saved.', 'Unknown choice'],[a[0],a[1],'L %s   S0 %s   H %s'%tuple(words['names']),
            ' 0  '+packet['console'][0],'* '+a[2],'M · 165.3 / 166.0 · '+a[3],a[4],'+ '+a[5],
            a[6]+' · S '+m['Save']+' · R '+a[7]+' · Q '+m['Cancel']+' > ',m['Selection saved. Hover over a name for details.'].split('.')[0],a[8]]))
    def t(ru,en): return aux.get(en,(ru,en)[language])
    obj=preferences166(p)
    before=json.dumps(obj,sort_keys=True)
    ed=read(ROOT/'edition.json')
    move={}
    old={n:p/file for file,group in ed['defaults1653']['settings'].items() for n in group}
    assert len(CHOICES166)==len(LABELS) and set(CHOICES166)==set(old)
    classic=set()
    for k,path in old.items():
        try:
            if not path.exists(): continue
            if path.stat().st_size>512: raise ValueError('Legacy size')
            data=json.loads(path.read_text(encoding='utf-8-sig'),object_pairs_hook=unique166)
            v=data['enable']
            if (data['build']==ed['build'] and set(data)=={'build','enable'} and
                (v is True if k not in CHOICES166[:2] else isinstance(v,list) and k in v
                 and len(set(v))==len(v) and set(v)<=set(CHOICES166[:2]))):continue
        except (ValueError,TypeError,KeyError,OSError):pass
        classic.add(k)
    while True:
        print('\nMyLitleOPT '+ed['version']+'    '+str(p))
        print(t('Одиночная игра · выбор применяется при следующем запуске','Single player · applies at next launch'))
        print(t('Профиль','Preset'),(packet['words']['names'][['light','standard','hard'].index(obj['preset'])] if packet else obj['preset']))
        print(t('L Лайт   S0 Стандарт   H Хард. Профиль применяется при запуске.','L Light   S0 Standard   H Hard. Presets apply on launch.'))
        print(t(' 0  С другими модами',' 0  With other mods'), '[+]' if obj['allow_other_mods'] else '[-]')
        for i,k in enumerate((*CHOICES166,*EXTRA169),1):
            flag='-' if k in obj['disabled'] else '+'
            tag=' * '+old[k].name if k in classic and k in old and old[k] not in move else ''
            if k=='atlas164' and 'station163' in obj['disabled']:tag+=' → 9'
            print(f'{i:2}  [{flag}] {packet["console"][i] if packet else LABELS169[i-1][language]}{tag}')
        if classic:print(t('* Старые файлы выключают пункт независимо от выбора. Проверьте их версию.','* Legacy files block this choice. Check their build.'))
        if not move and any(path.exists() for path in old.values()):
            print(t('M · перенести параметры 165.3 и 166.0 в меню. При сохранении оригиналы попадут в отдельную резервную папку.',
                    'M · import 165.3 and 166.0 choices. Saving moves the original overrides to a new backup folder.'))
        if move:print(t('Будет перенесено файлов','Files to import'),len(move))
        print(t('«+» разрешает проверку совместимости. Пункт 5 меняет баланс. Сохраните копию партии.','+ allows preflight. Option 5 changes balance. Back up your campaign.'))
        cmd=input(t('Номер для переключения · S сохранить · R сбросить · Q отменить > ','Number to toggle · S save · R reset · Q cancel > ')).lower().strip()
        if cmd=='q': return
        if cmd=='m':
            move,blocked=transferable(p,ed)
            obj['disabled']=sorted(set(obj['disabled'])|blocked)
            continue
        if cmd=='s':
            commit(p,ed,obj,before,move)
            print(t('Настройки сохранены.','Settings saved.'),p/PREF166)
            return
        try:edit(obj,cmd)
        except ValueError:print(t('Неизвестный пункт','Unknown choice'))

if __name__=='__main__':
    try:main(documents())
    except (ValueError,OSError,EOFError,RecursionError) as e:
        print('MyLitleOPT ·',e)
        sys.exit(1)
