# Сборка Dirty Profit 0.3.1

Собирать и проверять проект можно в облаке. Нужна полная история Git до `0b98ead` для тестов совместимости. Из корня ветки `feature/0.3.1-godot` в Bash на Linux x86_64 выполните

```bash
godot/tools/cloud-install.sh
source godot/tools/env.sh
godot --version
./run-godot.sh --headless -- --test
```

Для игры в графическом сеансе выполните `./run-godot.sh`. Редактор открывается командой `godot --editor --path godot` после установки. Сначала соберите библиотеку. [import.sh](../godot/tools/import.sh) добавляет путь расширения при отсутствии списка в кэше. Этот порядок предотвращает воспроизведённый сбой первого сканирования с уже заполненным кэшем документации. Существующий список сохраняется.

## Среда

| Компонент | Проверенная конфигурация |
|---|---|
| Сборочная ОС и компилятор | Debian 13 x86_64, GCC 14.2.0, C++20 |
| Godot и шаблоны | 4.7.2.stable.official.ed1daf0bf, GL Compatibility |
| godot-cpp | `godot-4.5-stable`, API 4.5, профиль [profile.json](../godot/native/profile.json) |
| Установка и сборка | Python 3.12.14, pip, SCons 4.9.1, Zig 0.13.0 |
| Windows x64 | MinGW-w64 GCC POSIX 14.2.0, заголовки 12.0.0, binutils 2.44 |
| macOS | Zig для двух целей, универсальный шаблон движка, встроенная подпись ad hoc |
| Визуальный тест | Xvfb 21.1.16, xauth, xkbcomp, X11, libGL, Mesa 25.0.7 llvmpipe |

Нужны Git, tar, curl, dpkg-deb, unzip и место для шаблонов, кэшей и архивов. Рекомендуется от 5 ГБ свободного места для чистой сборки. Точный список пакетов Debian есть в [workflow](../.github/workflows/godot.yml). Для сравнения со старой версией нужны рантайм SDL2 и Python с Pillow. В готовых пакетах 0.3.1 он не используется.

[setup.py](../godot/tools/setup.py) устанавливает инструменты в `build/probe` без системной установки. Скрипт проверяет SHA-256 по манифестам [godot-cpp](../godot/tools/godot-cpp.sha256), [шаблонов](../godot/tools/templates.sha256) и [MinGW](../godot/tools/mingw.sha256). Для облачной копии прямые загрузки Godot возвращали HTTP 403. В этом случае используются доступные jsDelivr и слой `barichello/godot-ci:4.7.2` с закреплённой суммой. Из слоя извлекаются нужные файлы. Поддерживается локальная копия `--layer /путь/к/слою.tar.gz`. В Actions параметр `--github` сначала запрашивает официальные сборки и исходники с GitHub. Все варианты проверяют одинаковые файлы.

## Экспорт

```bash
source godot/tools/env.sh
godot/tools/export.sh
(cd "$PROBE/archives" && sha256sum -c ./*.zip.sha256)
```

Можно выбрать один или несколько аргументов `Linux Windows macOS`. Библиотека Linux нужна и для импорта в редактор. Сборка macOS линкует два среза с запасом места под подпись Mach-O. Экспортёр создаёт приложение, подписанное ad hoc. Упаковщик проверяет состав, версии, обе архитектуры и наличие блоков подписи. `codesign --verify --deep --strict` выполняется на Mac. Сертификат Developer ID и нотарификация не используются. Gatekeeper может заблокировать загруженное приложение.

Готовые ZIP и их внешние `.sha256` лежат в `build/probe/archives`. Внутри есть инструкция с SHA Git, уведомления о лицензиях и `SHA256SUMS.txt`. Для сверки проверяйте внешний файл до распаковки, внутренний из корня распакованного пакета. Для проверки конкретной ревизии экспортируйте из чистой копии этой ревизии. В игровую сборку не входят файлы слотов и локальные настройки.

## Постоянная среда Dirty Profit Development

Подготовлен установщик в репозитории. Публикация настроек для следующих чатов выполняется владельцем среды.

1. Откройте **Settings → Codex Cloud → Environments → Dirty Profit Development → Edit**. Укажите репозиторий `HsSaab/ZavodGame` и ветку с миграцией.
2. В **Scripts → Install script** сохраните предыдущие шаги и добавьте блок ниже после получения исходников.

```bash
set -e
cd /workspace/ZavodGame
if test -x godot/tools/cloud-install.sh; then
  godot/tools/cloud-install.sh
fi
```

3. Нажмите **Apply to this chat**. В терминале чата настройки выполните

```bash
cd /workspace/ZavodGame
git branch --show-current
source godot/tools/env.sh
godot --version
test -s godot/bin/profit.so && test -s godot/bin/profit.dll
godot --headless --path godot -- --test
```

4. После строки `DIRTY_PROFIT days=30 frames=0 failures=0` выберите **Save for future chats**. В новом чате на ветке миграции повторите проверку. Если новая копия содержит только исходники, выполните `godot/tools/cloud-install.sh` в ней. Старые ветки без установщика пропустят блок.

## GitHub Actions

При push в рабочую ветку и PR в main [godot.yml](../.github/workflows/godot.yml) разделяет тесты ядра и экспорт. Экспортированные ZIP проходят проверки из архива, одни и те же файлы передаются в Windows и на Mac. Доступны артефакты `packages`, журнал ядра, журнал сборки, 19 снимков и логи Mac. Обработчик тега `v0.3.1*` после успешных проверок подготавливает проверенный комплект. Прав на запись релизов у workflow нет. Исторический [windows-build.yml](../.github/workflows/windows-build.yml) запускается вручную.

Далее сохранены команды [версии 0.3](https://github.com/HsSaab/ZavodGame/tree/0b98ead). Описания её прежней автопубликации и упаковки относятся к старому коммиту.

---

## Архив · Сборка Dirty Profit 0.3

Игрокам достаточно [готового архива](https://raw.githubusercontent.com/HsSaab/ZavodGame/main/downloads/DirtyProfit-0.3-Windows-x64.zip). Эта страница нужна для изменения игры и повторной проверки.

### Состав проекта

Код использует C++20 и SDL2. Единица трансляции — `src/main.cpp`. Стоимость внутри симуляции хранится в копейках. Один шаг равен 50 мс при скорости ×1. Каталог `tools/catalog.json` содержит исходные данные для `src/content.h`. После изменения справочника выполните `python3 tools/catalog.py`. Идентификаторы и их порядок важны для старых слотов внутри версии. Перед любым изменением структуры данных сделайте копии.

### Linux

Установите компилятор C++20 и SDL2. Из корня репозитория запустите

```bash
./build.sh
SDL_VIDEODRIVER=dummy ./build.sh --test
```

Скрипт копирует ресурсы в `build/assets`. На Linux x86-64 допускается системная библиотека `libSDL2-2.0.so.0` без заголовков. В этом случае используются объявления из `src/platform.h`. Для управления синхронизацией требуется SDL2 с функцией SDL_RenderSetVSync.

### Нативная сборка Windows

В MSYS2 UCRT64 с компилятором MinGW-w64, dlltool и unzip выполните `./build.sh`. Скрипт извлечёт SDL2.dll из готового комплекта, создаст библиотеку импорта из `tools/SDL2.def` и запустит собственную сборку. У такой сборки могут быть зависимости от библиотек компилятора в PATH. Для распространения используйте отдельную процедуру ниже.

### Переносимый пакет x64

Для выпуска использован Zig 0.13.0 и [SDL2 2.32.10 для Windows x64](https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10-win32-x64.zip). Из официального архива SDL2 поместите `SDL2.dll` и `README-SDL.txt` в папку `build/win`. В Linux с Zig, Python 3 и GNU objdump из корня проекта выполните

```bash
mkdir -p build/win
zig dlltool -m i386:x86-64 -d tools/SDL2.def -l build/SDL2.lib
zig c++ -target x86_64-windows-gnu -std=c++20 -O2 -s src/main.cpp build/SDL2.lib -o build/win/DirtyProfit.exe -Wl,--subsystem,windows
python3 tools/package.py build/win
(cd downloads && sha256sum -c DirtyProfit-0.3-Windows-x64.zip.sha256)
```

При установке Zig как пакета Python используйте `python -m ziglang` вместо `zig`. Пересборка обновляет локальные ZIP и SHA-256. Внутренние метки времени архива меняют его контрольную сумму.

Упаковщик проверяет формат EXE и DLL, наличие требуемых символов, размер фона, зависимости и целостность распакованных файлов. Затем нужно проверить архив на Windows. [Порядок испытаний](TESTS-0.3.md).

Релиз собирается без SDL3 и без стороннего установщика. В комплекте используется обычная SDL2. Замена DLL на вариант совместимости SDL2 поверх SDL3 изменит список зависимостей.

### Публикация

Проверки запускаются для основной ветки и ветки испытаний 0.3. На основной ветке после успешных проверок выполняется одноразовая публикация версии v0.3.0. Если релиз уже существует, его файлы сохраняются. Для следующей версии измените тег, названия пакетов и ссылки вместе.
