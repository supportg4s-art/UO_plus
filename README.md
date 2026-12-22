# UO+ — клиент для шарда Age of Power

UO+ — дополнение к старому клиенту Ultima Online 3.0 (`zlib1.dll`) для шарда [Age of Power](https://aop-online.net/):
своя сетка контейнеров, карта мира с радаром, окно лута, горячие клавиши и команды в стиле Injection, наборы
`arm`/`dress`, встроенные скрипты.

## Обновления

Лаунчер `UOPlus_Play.exe` (исходник в [`launcher/`](launcher)) при запуске читает [`manifest.json`](manifest.json) из этого репозитория: в нём номер версии и список файлов
с размером и контрольной суммой SHA-256. Лаунчер сравнивает их с файлами у игрока и скачивает только то, что
изменилось. Сами файлы последней версии лежат в папке [`files/`](files).

- `path` — куда положить файл относительно папки клиента (где `Client+inj_multi_*.exe`). Если в `uoplus.ini`
  в разделе `[files]` файл перенаправлен (например `verdata.mul=...`), лаунчер обновляет тот, что игра реально читает;
- `only_if_ours` — обновлять, только если там уже UO+ (так `zlib1.dll` Injection-а не тронется);
- `url` — откуда скачать;
- `sha256` — проверка, что файл скачан целиком и не подменён.

## Инструменты

- `tools/verdata_gumps.py` — разобрать verdata/patchdata на картинки гампов (PNG) и собрать обратно.
- `tools/uoplus_grid_gen.py` — собрать verdata UO+ с картинками сетки.
- `tools/patch_skin_loader.py` — вписать в `UOPlus.dll` подгрузку `UOPlus_skin.dll` (лесной вид окон UO+).

В репозитории нет и не должно быть логинов, паролей, `injection.xml`, `uo.cfg` и других личных настроек.

## Лаунчер

`UOPlus_Play.exe` в папке клиента: проверяет обновления, докачивает изменённое (прошлые файлы — рядом с `.old`),
кнопка «Играть» запускает клиент в размере окна из `uoplus.ini` (`[launch] size`). `UOPlus_Play.exe /play` — сразу играть
без окна. Кнопка «Настройки» (или `UOPlus_Play.exe /settings`) — вкладки Видео / Игра / Интерфейс / Полоски / Лут: пишет `uoplus.ini` и `ddraw.ini`, включает/выключает cnc-ddraw (`ddraw.dll(.off)`), пеньки — `[launch] penki=0` подключает `verdata_nopenki.mul` через `[files] verdata.mul` (если там своя verdata — не трогает). Если папка игры в реестре (`ExePath`) без файлов игры — прописывает свою (просит права администратора). Журнал — `uoplus_launcher.log`.

После каждой пересборки `files/verdata.mul` пересобрать и вариант без пеньков: `python tools/verdata_gumps.py drop files/verdata.mul files/penki/patchdata.mul files/verdata_nopenki.mul`. Сборка лаунчера и `UOPlus_skin.dll`: `launcher/build.sh`. Вид окон — `launcher/skin.h` и картинки `launcher/art`; выключается `[ui] skin=0`.

## Новая версия

1. Положить новые файлы в `files/`, 2. пересчитать `manifest.json` (размер, sha256) и поднять `version`, 3. запушить.
