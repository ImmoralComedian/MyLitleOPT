# Состав и происхождение

Частная среда Windows собрана из официального CPython embeddable package и двух неизменённых по содержимому колёс PyPI. Файл `source/dependencies.lock.json` фиксирует URL и SHA-256 исходных дистрибутивов. Лицензии поставляются в `payload/python/LICENSE.txt`, `payload/python/frida-17.24.3.dist-info/licenses/COPYING` и `payload/python/pefile-2024.8.26.dist-info/LICENSE`.

- CPython 3.14.5, Python Software Foundation. [Выпуск и исходники](https://www.python.org/downloads/release/python-3145/).
- Frida 17.24.3, Ole André Vadla Ravnås и участники проекта. [Официальный пакет](https://pypi.org/project/frida/17.24.3/), [исходный код привязки Python](https://github.com/frida/frida-python/tree/17.24.3), [исходный код Frida](https://github.com/frida/frida/tree/17.24.3).
- pefile 2024.8.26, Ero Carrera и участники проекта. [Официальный пакет](https://pypi.org/project/pefile/2024.8.26/).

Stellaris принадлежит правообладателям игры. Переносимый пакет использует уже установленную у игрока копию. Совместимость с интерфейсными модами определяется по набору игрока. Ссылки на имена графических объектов принадлежат соответствующим проектам. Исходники MyLitleOPT включены для проверки и редактирования.
