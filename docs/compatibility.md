# MyLitleOPT · Mod compatibility

[Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3845476324) · [Player guide](players.md) · [Русская версия](#ru)

**Stellaris 4.6.2 · Windows x64 · Single-player.** Put MyLitleOPT last. Each fix checks the files it needs on launch and uses temporary copies. Workshop updates and load order can change which fixes apply. Check mylitleopt_compatibility.json in your Stellaris documents folder for your own launch.

## Archives in 183.0

The loader can inspect ordinary ZIP32 archives using Store or Deflate. ZIP64, encrypted, split and unsupported archives can still leave a provider unverified. BPVR and the legacy BTS integration require real folders. In `mylitleopt_compatibility.json`, `playset166.providers183` records the position in load order, the Workshop ID when available and a short status. `zip` means the index was read. `missing_path` means no usable path was supplied. `unreadable_archive` means verification failed.

<a id="raptors"></a>

### Animated Raptor Portraits

The archived [original by silfae](https://steamcommunity.com/sharedfiles/filedetails/?id=872596925) stores its `descriptor.mod` in a ZIP using BZIP2 (method 12). The [183.0 reader](../workshop/payload/runtime/ui_compat/archive183.py) cannot verify that archive. The settings tab, version marker and population recovery can become unavailable.

To isolate this, disable the old item in a **copy of your playset** and check the main menu. The author recommends [the newer edition](https://steamcommunity.com/sharedfiles/filedetails/?id=3665532588). This combination has not been tested with MyLitleOPT. Do not assume saves from the old edition are interchangeable. Keep the original playset and save. If `population_supported` is false, do not load a campaign with unrecovered populations. [Recovery guide](players.md#save-recovery)

## Earlier integration checks

The following 23 entries cover integrations, dependencies and detection rules. “Matched” means a development build prepared matching files during a 23-mod test on 170.0. Only some entries were in that playset. The scripts were compared with 174.1. These historical checks do not certify every entry on 183.0. The current [offline tests](tests.md) include a UI Overhaul Dynamic layout.

| Workshop page | Scope | Offline test | What to expect |
|---|---|---|---|
| [UI Overhaul Dynamic](https://steamcommunity.com/sharedfiles/filedetails/?id=1623423360) | UI layout | Matched | The settings tab supports the matching UIOD layout. The vivarium and contacts checks are separate. UIOD is optional. |
| [UI Overhaul Dynamic - Dark UI](https://steamcommunity.com/sharedfiles/filedetails/?id=1993018111) | Requires a pair | Pair absent | The music player adjustment also needs Dark Blue UI Remake and a matching skin. |
| [! Dark Blue UI Remake](https://steamcommunity.com/sharedfiles/filedetails/?id=2411818376) | Conditional UI fix | Outside test | Graphics references, resource lists and music player positioning, including the combination with Dark UI. |
| [! Dark Blue UI Universal Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=2641256974) | Conditional UI fix | Outside test | Bottom bar layout for a specific UIOD and Gigastructures patch combination from the 4.4 branch. |
| [UI Overhaul Dynamic + Gigastructural Engineering](https://steamcommunity.com/sharedfiles/filedetails/?id=3002188516) | Conditional UI fix | Outside test | Panel placement for known 4.4 layouts. Both source layouts must match. |
| [Gigastructural Engineering & More](https://steamcommunity.com/sharedfiles/filedetails/?id=1121692237) | Version-specific optimization | Outside test | Version 3.41.3 with matching files only. Reduces repeated AMB and EHOF work and the frequency of selected AI events. |
| [SMO Optimization](https://steamcommunity.com/sharedfiles/filedetails/?id=3486725759) | 4.6 adaptation | Outside test | Selected outdated definitions and ethics from build 88 marked for 4.5. Only exact matches qualify. |
| [Ancient Cache of Technologies](https://steamcommunity.com/sharedfiles/filedetails/?id=1419304439) | 4.6 fixes | Matched | Selected conditions, definitions and localization. Two rule sets matched 30 and 12 entries in the offline check. |
| [Ancient Cache of Technologies: Override](https://steamcommunity.com/sharedfiles/filedetails/?id=1504307690) | 4.6 fixes | Matched | Selected ACOT definitions and two technology files with obsolete fields matched. |
| [Ancient Cache of Technologies: Extra Defines and Changes](https://steamcommunity.com/sharedfiles/filedetails/?id=2288335512) | Technology fix | Matched | Two matching technology files use a legacy AI update field. |
| [ACOT: Secrets Beyond The Gates - Updated](https://steamcommunity.com/sharedfiles/filedetails/?id=3671768845) | Script and technology fixes | Matched | Component scope checks and one technology file. Requires compatible ACOT and the updated add-on. |
| [Acquisition of Technology](https://steamcommunity.com/sharedfiles/filedetails/?id=2178603631) | Skipped on 7.2.12.0 | Version mismatch | Older rules target 7.2.10.0 and 7.2.11.0. No matching fix was applied on 7.2.12.0. |
| [Secrets of the Shroud](https://steamcommunity.com/sharedfiles/filedetails/?id=2820330517) | Conditional fixes | Outside test | Selected scripts and Russian strings. Requires exact file ownership and content. |
| [Пак переводов от Over \[4.4\]](https://steamcommunity.com/sharedfiles/filedetails/?id=3033118635) | 4.6 fixes | Matched | Two matching rules for Russian text and definitions in the ACOT compatibility set. |
| [Beyond The Shroud Revived \[4.6\]](https://steamcommunity.com/sharedfiles/filedetails/?id=3809070706) | Combined UI fix | Matched | Restores the contacts panel in the matching UIOD and Plentiful Traditions layout. |
| [Plentiful Traditions 4.x](https://steamcommunity.com/sharedfiles/filedetails/?id=1311725711) | Combined UI fix | Matched | Contacts panel with UIOD and Beyond The Shroud Revived. |
| [Guilli's Technologies](https://steamcommunity.com/sharedfiles/filedetails/?id=1793768254) | Technology fix | Matched | Two matching technology files had the legacy AI update field. |
| [BPVR - Compatibility Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=3576949303) | Playset-specific | Order mismatch | Missing-provider cleanup requires one exact 22-mod order. Skipped in the 23-mod check. |
| [Rus Perevod](https://steamcommunity.com/sharedfiles/filedetails/?id=2810284852) | Localization fix | Matched | Repairs matching text in 19 files if another mod has not replaced the same strings. |
| [! Better Performance & Utilities](https://steamcommunity.com/sharedfiles/filedetails/?id=2475302050) | Dependency check | Outside test | Checks for Core Framework of Kasako. No speed or stability claim for the combination. |
| [! Core Framework of Kasako](https://steamcommunity.com/sharedfiles/filedetails/?id=2466607238) | Dependency only | Outside test | Checks the provider file for Better Performance & Utilities. No edit to this mod. |
| [UI Overhaul Dynamic - Extended Topbar](https://steamcommunity.com/sharedfiles/filedetails/?id=1780481482) | Recognized only | Detected | The loader identifies this top bar. No dedicated fix. |
| [! Immersive Simple map UI !](https://steamcommunity.com/sharedfiles/filedetails/?id=2409044128) | Recognized only | Outside test | The loader identifies this map interface. No dedicated fix. |

Avoid combining native accelerators that modify the same game functions.

<a id="ru"></a>

## Совместимость с модами

**Stellaris 4.6.2 · Windows x64 · одиночная игра.** Ставьте MyLitleOPT последним. Исправления применяются к временным копиям. Оригиналы в Workshop сохраняются. После обновления чужого мода или смены порядка загрузки проверьте mylitleopt_compatibility.json в папке документов Stellaris.

### Архивы в 183.0

Загрузчик проверяет обычные ZIP32 с методами Store и Deflate. ZIP64, многотомные, зашифрованные и неподдерживаемые архивы могут помешать проверке. Для BPVR и старой интеграции BTS нужны папки. В `mylitleopt_compatibility.json` раздел `playset166.providers183` показывает позицию в порядке загрузки, номер Workshop при наличии и статус. При `zip` прочитан каталог архива, при `missing_path` отсутствует путь, при `unreadable_archive` архив не прошёл проверку.

### Animated Raptor Portraits

В [старой версии silfae](https://steamcommunity.com/sharedfiles/filedetails/?id=872596925) файл `descriptor.mod` сжат внутри ZIP методом BZIP2 (код 12). Загрузчик 183.0 не может проверить такой архив. Из-за этого могут пропасть вкладка настроек, метка версии и поддержка восстановления населения.

Для проверки отключите старый мод в **копии игрового набора** и дойдите до главного меню. Автор рекомендует [новое издание](https://steamcommunity.com/sharedfiles/filedetails/?id=3665532588). Мы не проверяли его с MyLitleOPT. Совместимость с прежними сохранениями неизвестна. Сохраните исходный набор и партию. Пока `population_supported` равно `false`, не загружайте партию с невосстановленным населением. [Инструкция](ru.md)

### Результаты прежних проверок

В таблице 23 мода, включая зависимости и распознаваемые элементы интерфейса. Часть из них входила в тестовую сборку. «Подготовлено» означает, что при стендовой проверке 170.0 нашлись подходящие файлы. Код этих исправлений сверили с 174.1. Полную совместимость всех позиций с 183.0 не проверяли. В [стендовые проверки 183.0](tests.md) вошла разметка UI Overhaul Dynamic.

| Страница в Workshop | Что делает MyLitleOPT | Проверка | Условия |
|---|---|---|---|
| [UI Overhaul Dynamic](https://steamcommunity.com/sharedfiles/filedetails/?id=1623423360) | Вкладка настроек и упрощённое окно вивария проверяются отдельно. | Подготовлено | Для вкладки проверяется разметка настроек. Поддержано и штатное окно. |
| [UI Overhaul Dynamic - Dark UI](https://steamcommunity.com/sharedfiles/filedetails/?id=1993018111) | Поправляет полосу музыкального плеера в совместной теме. | Нет пары | Только с Dark Blue UI Remake и подходящим оформлением. |
| [! Dark Blue UI Remake](https://steamcommunity.com/sharedfiles/filedetails/?id=2411818376) | Исправляет отдельные графические ссылки, списки ресурсов и положение плеера. | Вне набора | Отдельные проверки для самостоятельной темы и для сочетания с Dark UI. |
| [! Dark Blue UI Universal Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=2641256974) | Подстраивает нижнюю панель в связке с патчем интерфейса Gigastructures. | Вне набора | Только для проверенного сочетания с UI Overhaul Dynamic и патчем 4.4. |
| [UI Overhaul Dynamic + Gigastructural Engineering](https://steamcommunity.com/sharedfiles/filedetails/?id=3002188516) | Согласует положение панелей UIOD и Gigastructures. | Вне набора | Проверяется ветка 4.4 и исходная разметка обоих модов. |
| [Gigastructural Engineering & More](https://steamcommunity.com/sharedfiles/filedetails/?id=1121692237) | Реже запускает отдельные события ИИ. Сокращает повторные обходы списков AMB и EHOF. | Вне набора | Для собственной оптимизации требуется версия 3.41.3 с совпадающими файлами. |
| [SMO Optimization](https://steamcommunity.com/sharedfiles/filedetails/?id=3486725759) | Адаптирует отдельные определения и этики для 4.6. | Вне набора | Только для выпуска 88 с описанием совместимости 4.5 и известными файлами. |
| [Ancient Cache of Technologies](https://steamcommunity.com/sharedfiles/filedetails/?id=1419304439) | Исправляет проверенные условия, определения и строки локализации ACOT. | Подготовлено | Применяются только совпавшие исходники. Проверки отдельных файлов независимы. |
| [Ancient Cache of Technologies: Override](https://steamcommunity.com/sharedfiles/filedetails/?id=1504307690) | Исправляет отдельные определения расширения и устаревшие поля технологий. | Подготовлено | Каждый файл должен пройти проверку версии, структуры и владельца. |
| [Ancient Cache of Technologies: Extra Defines and Changes](https://steamcommunity.com/sharedfiles/filedetails/?id=2288335512) | Обрабатывает устаревшее поле ai_update_type в подходящих определениях. | Подготовлено | Это общий обработчик технологий. Охват подтверждён на файлах текущей сборки. |
| [ACOT: Secrets Beyond The Gates - Updated](https://steamcommunity.com/sharedfiles/filedetails/?id=3671768845) | Исправляет контекст проверки компонента корабля и устаревшие поля технологий. | Подготовлено | Для исправления контекста нужны совместимые ACOT и обновлённый Secrets Beyond The Gates. |
| [Acquisition of Technology](https://steamcommunity.com/sharedfiles/filedetails/?id=2178603631) | Предусмотрены отдельные правки событий, кораблей, профессий и текста. | Другая версия | Правки для 7.2.10.0 и 7.2.11.0 пропущены в 7.2.12.0. |
| [Secrets of the Shroud](https://steamcommunity.com/sharedfiles/filedetails/?id=2820330517) | Предусмотрены исправления отдельных сценариев и русских строк. | Вне набора | Сверяются описание мода, авторство файла и контрольная сумма. |
| [Пак переводов от Over \[4.4\]](https://steamcommunity.com/sharedfiles/filedetails/?id=3033118635) | Исправляет отдельные ошибки в русских строках и определениях. | Подготовлено | Поддержка относится к проверенным файлам пакета переводов. |
| [Beyond The Shroud Revived \[4.6\]](https://steamcommunity.com/sharedfiles/filedetails/?id=3809070706) | Возвращает дополнительные контакты в совместимой панели традиций. | Подготовлено | Нужны UIOD и Plentiful Traditions. Проверяется итоговая панель. |
| [Plentiful Traditions 4.x](https://steamcommunity.com/sharedfiles/filedetails/?id=1311725711) | Сохраняет панель контактов Beyond The Shroud в окне традиций. | Подготовлено | Один общий патч с Beyond The Shroud Revived и UIOD. |
| [Guilli's Technologies](https://steamcommunity.com/sharedfiles/filedetails/?id=1793768254) | Убирает устаревшее поле ai_update_type из подходящих технологий. | Подготовлено | Это общий обработчик технологий. Охват подтверждён на файлах текущей сборки. |
| [BPVR - Compatibility Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=3576949303) | Отключает ссылки на отсутствующие моды в проверенной версии патча BPVR. | Другой набор | Только для определённого порядка 22 модов. В тесте с 23 модами правка пропущена. |
| [Rus Perevod](https://steamcommunity.com/sharedfiles/filedetails/?id=2810284852) | Исправляет ранее проверенные ошибки чтения строк локализации. | Подготовлено | Только для совпавших исходных строк, без конкурирующих поставщиков. |
| [! Better Performance & Utilities](https://steamcommunity.com/sharedfiles/filedetails/?id=2475302050) | Проверяет обязательную зависимость известного выпуска. | Вне набора | Нужен Core Framework of Kasako. Отдельных ускорений мода эта проверка не добавляет. |
| [! Core Framework of Kasako](https://steamcommunity.com/sharedfiles/filedetails/?id=2466607238) | Проверяется как поставщик обязательных условий для Better Performance. | Вне набора | Проверяется наличие нужного файла. Сам мод не меняется. |
| [UI Overhaul Dynamic - Extended Topbar](https://steamcommunity.com/sharedfiles/filedetails/?id=1780481482) | Распознаётся как расширенная верхняя панель UIOD. | Распознано | Самостоятельная правка этой панели в проверке не обнаружена. |
| [! Immersive Simple map UI !](https://steamcommunity.com/sharedfiles/filedetails/?id=2409044128) | Распознаётся как мод интерфейса карты. | Вне набора | Отдельного исправления для этого идентификатора не найдено. |

Не рекомендуем одновременно запускать несколько ускорителей, меняющих одни и те же функции игры.
