# MyLitleOPT 172.0 · источники и совместимость

## Заимствованные идеи

- M142 и M143. [Yidhar / stellaris-perf](https://github.com/Yidhar/stellaris-perf/tree/4b7e5c6fd7165c0bd4d53c3e28adfe01d16a0fb3) применяет групповой поиск статических флагов и исключает обработку постоянных сроков. В MyLitleOPT поиск проверяет восемь 16-битных значений и позицию прошлого совпадения. Отрицательный ответ никогда не запоминается. Динамические имена проверяет игра. Обход сроков пропускается, если три списка согласованы и все сроки отрицательны. Нулевой срок обрабатывает игра.
- M144. Тот же проект управляет размером заданий для кораблей. [True Multi-Threading Stellaris](https://github.com/tom63001/TrueMultiThreadingStellaris) использует веса флотов. Местный алгоритм оценивает до 32 кораблей с учётом размера флота, участия в бою, списков участников, секций, орудий и ангаров. Размер порции меняется на время одного параллельного обхода. Свободные потоки сами забирают оставшуюся работу из очереди Stellaris. Списки целей и вооружение служат оценкой стоимости. Время отдельного ядра и факт выстрела не считываются.
- M145. [! Better Performance & Utilities](https://steamcommunity.com/sharedfiles/filedetails/?id=2475302050) использует команду игры set_update_modifiers_batch. Местный генератор ставит пары begin/end в проверенных последовательностях добавления и снятия бонусов. Он работает с временной проекцией базовых событий. Совпадающие имена файлов исключаются. Архивы и замены каталогов отключают обработку. Копии сценариев в дистрибутив не входят.

## Самостоятельные изменения

M036–M039 используют раздельную подготовку записей на потоках игры. Примером послужил [Stellaris-Perf-Accelerator](https://github.com/nsYW/Stellaris-Perf-Accelerator). Правила допуска оценок ИИ и сроки действия прежние. M055 развивает собственное хранение маршрутов. Идея сокращения повторных поисков встречается у True Multi-Threading Stellaris. M116 объединяет повторные прибавки в проверенном числовом пакете после округления. Эта реализация вдохновлена Better Performance & Utilities.

The three native adapters are local implementations. No external binaries are required. The numeric changes do not reuse third-party code. The notice below accompanies the algorithms studied in stellaris-perf.

## License notice

MIT License

Copyright (c) 2026 Yidhar

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
