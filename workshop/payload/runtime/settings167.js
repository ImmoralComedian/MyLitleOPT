/* 170. One selection for both thematic lists and the experimental filter.
 * Acknowledgements update the selection only. Widget writes belong to clicks. */
function screenText175(s){
    return s.replace(/‹/g,'<').replace(/›/g,'>').replace(/…/g,'...').replace(/—/g,'-');
}
function model167(cfg,post,apply=()=>true,annual=()=>2) {
    const words=cfg.words,ru=cfg.ru, t=(a,b)=>ru?a:(words&&words.text[b]||b), all=0x7fffff,bit=i=>1<<i;
    const c=cfg.catalog,groups=c.nav,sheets=c.sheets,slots=c.slots[cfg.layout];
    const labels=groups.map((g,i)=>words?words.nav[i]:ru?g.ru:g.en);
    const ratings=words?words.ratings:ru?['—','Слабое','Среднее','Сильное','Экстремальное']:['—','Low','Medium','High','Extreme'];
    const impact=words?words.impact:ru?['Незаметное','Небольшое','Заметное','Сильное']:['None','Minor','Noticeable','Major'];
    const badges={part:t('В модуле','Shared module'),service:t('По условиям','Automatic'),
                  recovery:t('Защита сейвов','Save recovery'),locked:t('Заблокировано','Blocked')};
    const profiles=['light','standard','hard'];
    const names=words?words.names:ru?['Лайт','Стандарт','Хард']:['Light','Standard','Hard'];
    let preset=cfg.preset,recorded=preset,applied=cfg.start,bulk=false;
    const same=(a,b)=>a.length===b.length&&a.every((id,i)=>b[i]===id);
    const launch=cfg.offline.slice();
    let offline=launch.slice(),recordedOff=launch.slice();
    const starting=()=>!same(offline,launch);
    const profileText=(name,i)=>name+(matches(profiles[i])&&changed()?' *':'');
    const changed=()=>draft!==stored||preset!==recorded||!same(offline,recordedOff);
    const matches=k=>draft===c.profiles[k].mask&&same(offline,c.profiles[k].off);
    const available=id=>!(cfg.unavailable178||[]).includes(id)&&
        (cfg.admitted[id]||launch.includes(id)||launch.includes(c.parents[id]));
    let stored=cfg.start,draft=stored,open=false,seq=0,pending=null,legacy=cfg.legacy;
    let section=0,page=0,failed=false,saved=false,incomplete=false;
    let sheet=section,parentPage=0,slotError=false,slotSaved=-1;
    const personal=(cfg.personal||[null,null,null]).slice();
    const pages=()=>Math.ceil(sheets[sheet].ids.length/slots);
    const at=i=>sheets[sheet].ids[page*slots+i];
    const isDetail=()=>sheet!==section;
    const slotKey=id=>typeof id==='string'&&/^slot[0-2]$/.test(id);
    const snapshot=()=>({mask:draft,preset,offline:offline.slice()});
    const saveSlot=j=>{
        pending={op:'personal',seq:seq+1,index:j,slot:snapshot()};
        post(pending);
    };
    function bundle(id,mask){
        const g=c.bundles[id];
        if(!g)return null;
        if(slotKey(id)){
            const i=Number(id.slice(-1)),writing=pending&&pending.op==='personal'&&pending.index===i;
            const slot=writing?pending.slot:personal[i],buttons=canEdit()||!!(pending&&pending.op==='personal');
            const active=slot&&slot.preset===preset&&slot.mask===draft&&same(slot.offline,offline);
            return {id,index:-1,rate:slot?names[profiles.indexOf(slot.preset)]:'—',impact:'',
                green:!!active&&!writing,clickable:!!slot&&buttons&&!cfg.personalLocked,
                value:slot?t('Загрузить','Load'):t('Пусто','Empty'),
                detail:buttons&&!cfg.personalLocked&&!slotError?
                    (slot?t('Заменить','Replace'):t('Записать','Save')):''};
        }
        if(id==='stations')return {id,index:-1,rate:'—',impact:'—',green:false,clickable:false,
                                    value:t('Не поддерживается','Unsupported')};
        const items=g.switches.map(i=>row(i,mask));
        const count=items.filter(v=>v.green).length;
        const full=count===items.length;
        const changedGroup=items.some(v=>v.index>=0?!!((draft^stored)&bit(v.index)):
                                                    offline.includes(v.id)!==recordedOff.includes(v.id));
        const any=items.some(v=>v.clickable);
        const v=full?t('Включено','Enabled'):count?t('Часть ','Partial ')+count+'/'+items.length:
                !any&&canEdit()?t('Недоступно','Unavailable'):t('Выключено','Disabled');
        return {id,index:-1,rate:ratings[Math.max(...g.switches.map(i=>cfg.rates[i]))],impact:'',
                green:full,clickable:any,value:v+(changedGroup?' *':''),
                detail:t('Состав  ›','Details  ›')};
    }
    function selectItem(id,on){
        const i=c.bits[id];
        if(i>=0)draft=on?draft|bit(i):draft&~bit(i);
        else if(on)offline=offline.filter(x=>x!==id);
        else if(!offline.includes(id))offline=offline.concat([id]).sort((a,b)=>a-b);
    }
    function useChoice(p){
        bulk=true;preset=p.preset;draft=p.mask;offline=p.offline.slice();saved=false;
    }
    function toggle(item){
        const id=item.id;
        if(slotKey(id)){useChoice(personal[Number(id.slice(-1))]);return;}
        if(typeof id==='string'){
            const active=c.bundles[id].switches.map(i=>row(i,preview(draft))).filter(v=>v.clickable);
            const on=active.some(v=>v.index>=0?!(draft&bit(v.index)):offline.includes(v.id));
            // A bundle may include a prerequisite before its consumers.
            for(const i of c.bundles[id].switches){
                const v=row(i,preview(draft));
                if(v.clickable||(!on&&active.some(x=>x.id===i)))selectItem(i,on);
            }
        }else selectItem(id,item.index>=0?!(draft&bit(item.index)):offline.includes(id));
    }
    function effective(mask){
        let v=mask&cfg.live;
        // The playset preference controls the same nineteen experiments as in 168.
        if(cfg.mixed&&!(v&1))v&=0x700000;
        if(!(v&bit(9)))v&=~bit(12);
        return v;
    }
    const canEdit=()=>!pending&&!cfg.locked&&!failed&&!incomplete;
    function preview(mask){
        // Active and pending settings are kept separate, even across a rejected save.
        return effective(mask);
    }
    function row(id,mask){
        if(id===undefined)return null;
        if(typeof id==='string')return bundle(id,mask);
        const i=c.bits[id],kind=c.kind[id],paired=c.pairs[id],group=paired||id;
        const parent=c.parents[group];
        const blocked=parent!==undefined&&(!available(parent)||(c.bits[parent]>=0?!(mask&bit(c.bits[parent])):offline.includes(parent)));
        const allowed=!(id===130&&cfg.mixed)&&available(group)&&(i<0||!!(cfg.live&bit(i)));
        const chosen=i>=0?!!(mask&bit(i)):!offline.includes(group);
        const selectable=i>=0||kind==='startup';
        const enabled=allowed&&chosen&&!blocked&&selectable;
        let value=badges[kind];
        if(kind==='pair'){
            value=group===20?t('С населением','With population'):group===66?t('С боем в космосе','Space combat'):
                 group===32?t('С автомодиф.','Auto-modding'):t('С фауной','With fauna');
            if(!chosen)value=t('Связка выкл.','Group off');
        }else if(!allowed&&kind!=='locked')value=t('Недоступно','Unavailable');
        else if(selectable){
            value=enabled?t('Включено','Enabled'):t('Выключено','Disabled');
            if(i<0){
                value=enabled?t('Вкл. при старте','On at startup'):t('Выкл. при старте','Off at startup');
                if(blocked)value=id>=146?t('Нужна основа','Needs parent'):parent===36?t('Нужен кеш','Needs cache'):t('Нужен допуск','Needs admission');
                if(offline.includes(id)!==recordedOff.includes(id))value+=' *';
            }else{
                if(i>0&&i<20&&cfg.mixed&&!(draft&1)&&(draft&bit(i)))value=t('Сборка выкл.','Playset off');
                else if(i===12&&(draft&bit(12))&&!(mask&bit(9)))value=t('Нужны станции','Needs stations');
                if((draft^stored)&bit(i))value+=' *';
            }
        }else if(id===121)value=t('При установке','At setup');
        return {id,rate:ratings[cfg.rates[id]],impact:id?impact[c.impact[id]]:'—',
                value,green:enabled,clickable:allowed&&selectable&&!blocked&&canEdit(),index:i};
    }
    function view(){
        const projected=preview(draft),rows=[];
        let count=0;
        for(let i=1;i<=22;i++)if(projected&bit(i))count++;
        for(const id of c.startup)if(row(id,projected).green)count++;
        for(let j=0;j<slots;j++)rows.push(row(at(j),projected));
        let text=t('Наведите на название, чтобы узнать подробности. Зелёным отмечен ваш выбор.',
                   'Hover over a name for details. Selected options are green.');
        if(section===13)text=t('Эксперимент. Готовые оценки действуют до конца месяца. Возможны пропуски событий ИИ.','Experimental. Estimates last through month end. AI events may be missed.');
        if(section===1)text=t('Здесь собраны функции с сильным влиянием на скорость или игровой процесс.','These features can have a major effect on speed or gameplay.');
        if(legacy&&section===0)text=t('Наведите на название для подсказки. При сохранении создаётся копия старых настроек.','Hover over a name for details. Saving backs up previous settings.');
        if(saved)text=t('Выбор сохранён. Наведите на название для подсказки.','Selection saved. Hover over a name for details.');
        let hint='';
        if((draft&bit(12))&&!(draft&bit(9)))hint=t('Для индекса систем включите «Цели станций ИИ».','The system index needs AI station targeting.');
        if(cfg.mixed&&!(draft&1))hint=t('В этом наборе отключатся 19 дополнительных функций.','This playset will skip the 19 extra options.');
        const y=annual();
        if(y!==2&&Number(!!(projected&32))!==y)hint=t('Смена выплат начнёт действовать в январе.','The new payment mode starts in January.');
        if(hint)text=hint;
        if(changed())text=hint
            ?hint+'  '+t('Нажмите «Применить», чтобы сохранить.','Select Apply to save.')
            :t('Нажмите «Применить» для всех разделов. Переход на обычную вкладку отменит правки.','Apply saves all sections. Switching to a standard tab cancels edits.');
        if((draft^stored)&bit(22))text=t('Видимость ИИ изменится при следующем обновлении обзора. Нажмите «Применить».','AI vision changes on the next visibility update. Select Apply.');
        if(starting())text=changed()
            ?t('Предпросмотр. Нажмите «Применить» и перезапустите Stellaris для применения.','Preview. Select Apply and restart Stellaris to apply all changes.')
            :t('Сохранено. Для применения всех изменений перезапустите Stellaris.','Settings saved. Restart Stellaris to use the new selection.');
        if(!starting()&&!same(recordedOff,launch))text=t('Примените выбор, чтобы отменить смену профиля.','Select Apply to cancel the preset change.');
        if(groups[section].key==='dlc'&&!changed())text=t('Ускорения зависят от доступных дополнений. Поиск целей станциями работает и в базовой игре.','Optimizations depend on enabled expansions. Station targeting also works in the base game.');
        if(groups[section].key==='personal'){
            text=t('Запись сохраняет ваш выбор отдельно. После загрузки нажмите «Применить».','Save stores your selection separately. After loading, select Apply.');
            if(cfg.personalLocked||slotError)text=t('Запись профилей недоступна. Проверьте mylitleopt_presets.json.','Cannot write presets. Check mylitleopt_presets.json.');
            else if(slotSaved>=0)text=t('Записан профиль ','Saved preset ')+(slotSaved+1)+t('. Текущие параметры игры не изменены.','. Active game settings are unchanged.');
        }
        if(pending)text=pending.op==='personal'?t('Профиль передан на запись. «Загрузить» показывает выбор до применения.','Preset submitted. Load previews its settings before applying.'):t('Сохранение…','Saving…');
        if(failed)text=t('Не удалось сохранить выбор. Проверьте файл настроек.','Could not save your selection. Check the settings file.');
        if(incomplete)text=t('Выбор записан. Часть функций недоступна в этой сессии.','Saved. Some features are unavailable for this session.');
        if(cfg.locked)text=t('Неизвестный файл настроек. Доступен только просмотр.','Unrecognized settings file. Read only.');
        return {open,section,sheet,labels,rows,text,page,pages:pages(),heading:(words?words.nav[sheet]:ru?sheets[sheet].ru:sheets[sheet].en)+'   ·   '+sheets[sheet].ids.length,
                brand:cfg.tabMarker178||'MyLitleOPT',
                count:t('Выбрано   ','Selected   ')+count+' / '+(22+c.startup.length),
                pageNo:(page+1)+' / '+pages(),prevText:t('‹   Назад','‹   Previous'),nextText:t('Далее   ›','Next   ›'),
                profileIndex:profiles.findIndex(matches),lightText:profileText(names[0],0),standardText:profileText(names[1],1),
                hardText:profileText(names[2],2),backText:isDetail()?t('‹   К разделу','‹   To section'):t('Отмена','Cancel'),saveText:t('Применить','Apply')};
    }
    function close(){
        open=false;
        if(!pending||pending.op==='personal'){bulk=false;draft=stored;preset=recorded;offline=recordedOff.slice();}
    }
    function click(key){
        if(key==='tab'){open=true;return view();}
        if(!open)return view();
        if(pending&&pending.op==='personal'&&key==='save')return view();
        if(key==='back'&&isDetail()){sheet=section;page=parentPage;return view();}
        if(key==='exit'||key==='back'){close();return view();}
        if(/^group(?:[0-9]|1[0-3])$/.test(key)&&Number(key.slice(5))<groups.length){
            sheet=section=Number(key.slice(5));page=0;saved=false;
        }else if(/^detail(?:[0-9]|1[0-3])$/.test(key)&&Number(key.slice(6))<slots){
            const id=at(Number(key.slice(6)));
            if(slotKey(id)){
                if(canEdit()&&!cfg.personalLocked&&!slotError)saveSlot(Number(id.slice(-1)));
            }else if(typeof id==='string'&&Number.isInteger(c.bundles[id].page)){
                parentPage=page;sheet=c.bundles[id].page;page=0;
            }
        }else if(key==='prev'||key==='next'){
            page=(page+pages()+(key==='next'?1:-1))%pages();
        }else if(canEdit()){
            if(key==='save'){
                if(legacy||changed()){
                    pending={op:'save',seq:seq+1,mask:draft,migrate:legacy,preset,offline:offline.slice()};
                    post(pending);
                }
                close();
            }else if(profiles.includes(key)){
                slotSaved=-1;useChoice({preset:key,mask:c.profiles[key].mask,offline:c.profiles[key].off});
            }else if(/^toggle(?:[0-9]|1[0-3])$/.test(key)){
                const j=Number(key.slice(6));
                if(j<slots){
                    const item=row(at(j),preview(draft));
                    if(item&&item.clickable){slotSaved=-1;toggle(item);}
                }
            }
        }
        return view();
    }
    function ack(message) {
        if(!pending)return;
        if(message&&message.ok===true&&message.seq<pending.seq)return;
        const request=pending;pending=null;
        if(request.op==='personal'){
            if(!message||message.ok!==true||message.seq!==request.seq){slotError=true;return;}
            seq=request.seq;personal[request.index]=request.slot;slotSaved=request.index;return;
        }
        if(!message||message.ok!==true||message.seq!==request.seq){failed=true;draft=stored;preset=recorded;offline=recordedOff.slice();return;}
        const delta=request.mask^stored;
        seq=request.seq;stored=draft=request.mask;legacy=false;saved=true;
        preset=recorded=request.preset;recordedOff=request.offline.slice();offline=recordedOff.slice();
        // A bulk preset is staged intact. A later manual live change must
        // never publish other, still pending, bits of the preset.
        const next=!starting()?stored:bulk?applied:((applied&~delta)|(stored&delta));
        bulk=false;
        if(next===applied)return;
        try{incomplete=apply(effective(next))!==true;if(!incomplete)applied=next;}catch(_){incomplete=true;}
    }
    return {view,click,ack,reset:close,effective};
}

/* A module only joins if preflight admitted it. Bind before simulation, pin
 * the controller and never unload a listener. No UI, IO or JS on workers. */
function live168(cfg,game,native){
    if(cfg.fixture)return {apply:()=>true,annual:()=>2};
    const attached=[];
    let owner=null,publish=null,year=null;
    for(const row of cfg.libraries){
        const m=Process.getModuleByName(row.name);
        if(m.path.replace(/\//g,'\\').toLowerCase()!==row.path.toLowerCase())throw Error('Settings DLL path');
        function fn(name,ret,args){
            const entry=m.getExportByName(name);
            if(!entry.equals(m.base.add(row.exports[name])))throw Error('Settings DLL contract');
            return native(entry,ret,args);
        }
        if(!owner){
            owner=fn('mlo168_word','pointer',[])();
            if(owner.isNull()||owner.compare(m.base)<0||owner.add(8).compare(m.base.add(m.size))>0||
               (owner.toUInt32()&7)!==0)throw Error('Invalid settings word');
            publish=fn('mlo168_publish','uint',['uint']);
        }
        if(fn('mlo168_bind','uint',['pointer','uint'])(owner,cfg.live&0xfffff)!==168)throw Error('Settings bind');
        if(row.annual)year=fn('mlo168_year','uint',[]);
        attached.push({m,status:fn('mlo168_status','uint',[])});
    }
    const timer=cfg.timer?minister168(game.base,cfg.timer):null;
    // All modes are part of the installed adapters. Do not refresh an economic
    // epoch on an unrelated Apply or repeat startup's initial selection.
    const extra=[];
    let prior=cfg.start&0x700000;
    for(const row of cfg.extras){
        const cost=row.bit===20,sight=row.bit===22;
        if((!cost&&!sight&&row.bit!==21)||row.fn!==(sight?'selection169_sight':cost?'economy138_mode':'input_mode135'))
            throw Error('Unsupported settings mode');
        const m=Process.getModuleByName(row.name);
        if(m.path.replace(/\//g,'\\').toLowerCase()!==row.path.toLowerCase())throw Error('Mode owner');
        const address=m.getExportByName(row.fn);
        if(!address.equals(m.base.add(row.entry))||row.entry<=0||row.entry>=m.size)throw Error('Mode contract');
        const call=native(address,'uint',(cost||sight)?['uint']:['uint','uint']);
        extra.push({bit:1<<row.bit,m,set:(cost||sight)?x=>call(x):x=>call(x,30)});
    }
    if(extra.reduce((v,row)=>v|row.bit,0)!==(cfg.live&0x700000))throw Error('Missing modes');
    function apply(mask){
        if(!Number.isInteger(mask)||mask<0||(mask&~cfg.live)||((mask&4096)&&!(mask&512)))return false;
        const modes=mask&0x700000;
        mask&=0xfffff;
        if(!publish&&(mask&~257))return false;
        for(const row of extra)if((prior^modes)&row.bit){
            if(row.set((modes&row.bit)?1:0)!==1)return false;
            prior^=row.bit;
        }
        if(publish&&publish(mask)!==168)return false;
        if(timer)timer.write((mask&256)!==0);
        return attached.every(i=>i.status()===mask);
    }
    return {apply,annual:()=>year?year():2,attached,timer,owner};
}
/* The existing timer adapter verifies the entire function, its callers and
 * the dispatch tables and sets 180 before this optional integration. Redirect
 * just its one 10-byte reset, once, in the owned gated startup. Both leaves
 * reproduce that store and rejoin at the original monthly decrement. The
 * following DEC/CMP always defines the next condition. No register, stack,
 * call or return changes. The only live write is to an aligned private flag. */
function minister168(base,cfg){
    const target=base.add(0x1cc1470),resume=target.add(10);
    if(cfg.rva!==0x1cc10f0||cfg.body.length!==1105||cfg.body[0x386]!==7||
       !base.add(0x3359b98).readPointer().isNull()&&base.add(0x3359b98).readPointer().add(0xa0).readU8()===1)
        throw Error('Minister startup contract');
    const before=cfg.body.slice();before[0x386]=180;
    const verify=expect=>{
        const current=new Uint8Array(base.add(cfg.rva).readByteArray(expect.length));
        if(expect.some((b,i)=>b!==current[i]))throw Error('Minister owner changed');
    };
    verify(before);
    const store=before.slice(0x380,0x38a);
    if(store[0]!==0xc7||store[1]!==0x87||store[2]!==52||store[3]!==3||store[4]||store[5]||store[7]||store[8]||store[9])
        throw Error('Unexpected weekly reset');
    const page=Memory.alloc(2*Process.pageSize,{near:target,maxDistance:0x3fff0000});
    const flag=page.add(Process.pageSize);
    const d32=(a,b)=>{
        const d=b.sub(a).toInt32();
        if(!a.add(d).equals(b))throw Error('Timer distance');
        return [d&255,(d>>>8)&255,(d>>>16)&255,(d>>>24)&255];
    };
    const weekly=store.slice();weekly[6]=7;
    const code=[0x80,0x3d,...d32(page.add(7),flag),0,0x74,15,
        ...store,0xe9,...d32(page.add(24),resume),...weekly,0xe9,...d32(page.add(39),resume)];
    flag.writeU32(1);
    page.writeByteArray(code);
    if(!Memory.protect(page,Process.pageSize,'r-x')||
       new Uint8Array(page.readByteArray(39)).some((b,i)=>b!==code[i]))throw Error('Timer mapping');
    const start=[0xe9,...d32(target.add(5),page),0x90,0x90,0x90,0x90,0x90];
    Memory.patchCode(target,10,p=>p.writeByteArray(start));
    before.splice(0x380,10,...start);
    verify(before);
    return {page,flag,write(on){flag.writeU32(on?1:0);}};
}

function bridge167(cfg){
    const game=Process.getModuleByName('stellaris.exe'),base=game.base;
    const native=(address,ret,args)=>new NativeFunction(address,ret,args,{exceptions:'propagate'});
    const inside=p=>!p.isNull()&&p.compare(base)>=0&&p.compare(base.add(game.size))<0;
    const valid=p=>!p.isNull()&&inside(p.readPointer());
    const method=(p,offset,args)=>{
        if(!valid(p))throw Error('Settings control type');
        const fn=p.readPointer().add(offset).readPointer();
        if(!inside(fn))throw Error('Settings method outside game');
        return native(fn,'void',args);
    };
    for(const [offset,expected] of cfg.guards){
        const raw=new Uint8Array(base.add(offset).readByteArray(expected.length));
        if(expected.some((b,i)=>raw[i]!==b))throw Error('Settings ABI mismatch');
    }
    const panel=native(base.add(0x1de3170),'pointer',['pointer','pointer','pointer']);
    const button=native(base.add(0x1de49f0),'pointer',['pointer','pointer']);
    const box=native(base.add(0x1de4a70),'pointer',['pointer','pointer']);
    const set=native(base.add(0x1dd4ee0),'void',['pointer','pointer']);
    // Bounded intern table. Retain both the borrowed string and its UTF-8 bytes.
    const pool=new Map();
    function string(s){
        if(!pool.has(s)){
            if(pool.size>=1024)throw Error('Unexpected settings text');
            const data=Memory.allocUtf8String(s),len=unescape(encodeURIComponent(s)).length;
            const obj=Memory.alloc(48);
            obj.writeU32(1);obj.add(16).writePointer(data);
            obj.add(32).writeU64(len);obj.add(40).writeU64(Math.max(16,len));
            pool.set(s,{obj,data});
        }
        return pool.get(s).obj;
    }
    function find(p,key,fn){
        const v=string('mlo167_'+key);
        const child=fn===panel?panel(v,p.add(0x888),p.add(0x870)):fn(p,v);
        if(!valid(child))throw Error('Missing setting '+key);
        return child;
    }
    function mover(p){
        // The button's +0x30 is a different API. Only a container may be moved.
        if(!p.readPointer().equals(base.add(0x2789d50))||
           !p.readPointer().add(0x30).readPointer().equals(base.add(0x1dd9b90))||
           !p.readPointer().add(0x1f8).readPointer().equals(base.add(0x1dddad0)))
            throw Error('Unsupported settings container');
        const move=method(p,0x30,['pointer','uint64']);
        return (x,y)=>{
            move(p,uint64(y>>>0).shl(32).or(uint64(x>>>0)));
            if(p.add(0xa88).readS32()!==x||p.add(0xa8c).readS32()!==y)
                throw Error('Settings position not applied');
        };
    }
    Script.pin();
    const policy=live168(cfg,game,native);
    const vm=model167(cfg,msg=>send(msg),policy.apply,policy.annual);
    if(!policy.apply(vm.effective(cfg.start)))throw Error('Settings activation failed');
    function listen(){recv('result167',message=>{vm.ack(message);listen();});}
    listen();
    const observers=new Map();
    let bound=null,serial=0;
    const keep=new NativeCallback((o,flags)=>o,'pointer',['pointer','uint']);
    const table=Memory.alloc(256);
    Memory.copy(table,base.add(0x2539dc8),256);
    table.writePointer(keep);
    function subscribe(ctrl,key,instance){
        const signal=ctrl.add(0xd8);
        const add=method(signal,8,['pointer','pointer']);
        let node=ctrl.add(0xe8).readPointer(),left=256;
        while(!node.isNull()&&left-->0){
            const old=observers.get(node.readPointer().toString());
            if(old){
                if(old.key!==key)throw Error('Duplicate settings observer');
                old.serial=instance.serial;
                return;
            }
            node=node.add(16).readPointer();
        }
        if(!node.isNull()||observers.size>=2048)throw Error('Settings signal capacity');
        const obj=Memory.alloc(26*8),target=Memory.alloc(8);
        const slot={obj,target,key,serial:instance.serial};
        slot.cb=new NativeCallback(arg=>{
            const b=bound;
            if(!b||b.serial!==slot.serial||!arg.equals(target))return;
            b.click(key);
        },'void',['pointer']);
        obj.writePointer(table);obj.add(8).writePointer(target);obj.add(16).writePointer(slot.cb);
        observers.set(obj.toString(),slot);
        add(signal,obj);
    }
    function bind(self){
        const root=self.add(0x78).readPointer(),stock=self.add(0x3180).readPointer();
        if(!valid(root)||!valid(stock))return;
        const page=find(root,'page',panel),header=find(root,'header',panel),tab=find(header,'tab',button);
        if(!tab.readPointer().equals(base.add(0x278f378))||
           !tab.readPointer().add(0xb0).readPointer().equals(base.add(0x1e16ed0)))
            throw Error('Unsupported settings tab');
// Static hover labels live in page-specific containers. Bind the
        // small, fixed set of interactive slots once per settings view.
        const place=mover(page),show=mover(header),pager=find(page,'pager',panel);
        const showPager=mover(pager),frame=method(tab,0xb0,['pointer','uint']);
        const fields={},controls=[[tab,'tab']],tabs=[];
        const slots=cfg.catalog.slots[cfg.layout],delta=Math.floor(((cfg.layout==='uiod'?876:562)-160)/slots);
        const sheets=new Map(),bands=[],lights=[],hits=[],details=[];
        for(const name of ['message','heading','count','backText','lightText','standardText','hardText','saveText'])
            fields[name]=find(page,name,box);
        if(cfg.tabMarker178)fields.brand=find(page,'brand',box);
        for(const name of ['prevText','nextText','pageNo'])fields[name]=find(pager,name,box);
        for(const key of ['prev','next'])controls.push([find(pager,key,button),key]);
        for(let i=0;i<5;i++){
            const ctrl=button(stock,string(cfg.stock[i]));
            if(!valid(ctrl)||!ctrl.readPointer().equals(tab.readPointer()))throw Error('Settings navigation ABI');
            tabs.push(ctrl);controls.push([ctrl,'stock'+i]);
        }
        for(let i=0;i<cfg.catalog.sheets.length;i++){
            for(let j=0;j*slots<cfg.catalog.sheets[i].ids.length;j++){
                const k=i+'_'+j;
                sheets.set(k,mover(find(page,'names'+k,panel)));
            }
            if(i>=cfg.catalog.nav.length)continue;
            controls.push([find(page,'group'+i,button),'group'+i]);
            for(const prefix of ['link','mark'])fields[prefix+i]=find(page,prefix+i,box);
        }
        for(let i=0;i<slots;i++){
            const detail=find(page,'detailHit'+i,panel);
            details.push(mover(detail));
            controls.push([find(detail,'detail'+i,button),'detail'+i]);
            for(const prefix of ['score','detailText','rate','impact','on','value'])fields[prefix+i]=find(page,prefix+i,box);
            bands.push(mover(find(page,'band'+i,panel)));
            lights.push(mover(find(page,'light'+i,panel)));
            const hit=find(page,'hit'+i,panel);
            hits.push(mover(hit));
            controls.push([find(hit,'toggle'+i,button),'toggle'+i]);
        }
        let sheet='';
        for(const placeNames of sheets.values())placeNames(4096,78);
        const presets=['light','standard','hard'].map(k=>mover(find(page,'chosen'+k,panel)));
        for(const key of ['back','light','standard','hard','save'])controls.push([find(page,key,button),key]);
        let active=false,selected=0,painted={};
        const draw=(name,value)=>{
            if(painted[name]!==value){set(fields[name],string(screenText175(value)));painted[name]=value;}
        };
        function select(index){
            for(let i=0;i<tabs.length;i++)frame(tabs[i],i===index?2:1);
            frame(tab,index===tabs.length?2:1);
        }
        const instance={serial:++serial,click(key){
            const other=key.startsWith('stock');
            if(other)selected=Number(key.slice(5));
            const v=vm.click(other?'exit':key);
            if(v.open){
                for(const k of ['heading','pageNo','count','prevText','nextText','backText','lightText','standardText','hardText','saveText'])draw(k,v[k]);
                if(cfg.tabMarker178)draw('brand',v.brand);
                draw('message',v.text);
                for(let j=0;j<3;j++)presets[j](j===v.profileIndex?460+196*j:4096,cfg.layout==='uiod'?830:516);
                for(let i=0;i<v.labels.length;i++){
                    draw('link'+i,v.labels[i]);draw('mark'+i,i===v.section?'›':'');
                }
                const target=v.sheet+'_'+v.page;
                if(target!==sheet){
                    if(sheet)sheets.get(sheet)(4096,78);
                    sheets.get(target)(270,78);
                    sheet=target;
                }
                showPager(v.pages>1?780:4096,0);
                for(let i=0;i<slots;i++){
                    const item=v.rows[i],y=78+i*delta,top=y+Math.floor((delta-37)/2);
                    const green=item&&item.green;
                    bands[i](item?254:4096,y);
                    lights[i](green?1048:4096,top);
                    hits[i](item&&item.clickable?1036:4096,top-12);
                    const extra=item&&item.detail;
                    details[i](extra?838:4096,top-12);
                    draw('detailText'+i,extra||'');
                    draw('score'+i,extra?item.rate:'');
                    draw('rate'+i,item&&!extra?item.rate:'');
                    draw('impact'+i,item&&!extra?item.impact:'');
                    draw('on'+i,green?item.value:'');
                    draw('value'+i,item&&!green?item.value:'');
                }
                if(!active)place(10,cfg.top);
                select(tabs.length);
            }else if(active){
                place(4096,cfg.top);
                select(selected);
            }
            active=v.open;
        }};
        for(const [ctrl,id] of controls)subscribe(ctrl,id,instance);
        vm.reset();
        place(4096,cfg.top);
        frame(tab,1);
        bound=instance;
        show(cfg.tabx,cfg.taby);
    }

    const listener=Interceptor.attach(base.add(0x1233030),{
        onEnter(args){this.view=args[0];bound=null;},
        onLeave(ret){if(ret.toInt32()&255)bind(this.view);}
    });
    // These are non-owning signals. The page and all subscriptions stay rooted
    // through game teardown. Never detach or invoke a widget from an async ack.

    Interceptor.flush();
    return {listener,observers,table,keep,vm,pool};
}
if(typeof module!=='undefined'&&typeof Process==='undefined')module.exports={model167};
else{
    const page167=bridge167(opt167);
    rpc.exports={ready(){return {installed:!!page167.listener};}};
}
