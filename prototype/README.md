# Dirty Profit 0.3.1 · Первая линия

Это отдельный технический прототип на ветке `feature/0.3.1-godot`. Он открывается сразу в цехе 20 декабря 1991 года. Сохранения DP03 не читает и не записывает. Исходная [игра 0.3](../README.md) по-прежнему собирается отдельно. [Результаты проверки и границы прототипа](REPORT.md).

## Как проверить продажу

1. Распакуйте весь ZIP в отдельную папку. В Windows запустите `DirtyProfit.exe`, в Linux — `./DirtyProfit.x86_64`. Если права потеряны, выполните `chmod +x DirtyProfit.x86_64`. Нужны драйвер OpenGL 3.3 и для Linux glibc от 2.38. Godot и SDL2 устанавливать для игры не требуется.
2. Нажмите **4**. В левом доке есть 60 единиц руды, автозаказ включён. С первого шага из 16 000 ₽ вычтутся 820 ₽ за следующую машину. Примерно через 63 секунды при ×4 в правом доке будет достаточно железа для полной партии.
3. Откройте **Рынок** кнопкой, клавишей **M** или щелчком по правому доку. Проверьте груз в 60 слитков и нажмите **Отправить груз**. При ×4 погрузка займёт 7,5 секунды. Выручка составит 1 500 ₽, перевозка обойдётся в 220 ₽. В цехе появится уведомление о поступлении 1 280 ₽.
4. Нажмите на сумму сверху. Сверьте кассу и доступный остаток. Электричество резервируется по ходу смены и списывается при закрытии. Автозаказ сырья оплачивается независимо от отгрузки. Его можно отключить в **Снабжении** или через левый док. Заказанная машина завершит рейс.

Клавиши **1**, **2**, **4** меняют скорость, **Пробел** переключает паузу. При открытом рынке и снабжении время идёт, там тоже работает пробел. **Esc** закрывает окно или открывает меню. В конце смены доступны повтор и выход.

## Сборка в облаке

Команды выполняются из корня репозитория в Bash на Debian 13 x86_64. В базовом образе нужны Git, tar, curl, dpkg-deb, Python 3 с pip, g++ с C++20, binutils. Для графических тестов нужны библиотеки X11, xauth, xkbcomp, Mesa и libGL. Xvfb можно получить скриптом. Для старого теста нужен рантайм SDL2. Для записи MP4 нужен FFmpeg с libx264. Оставьте около 4 ГБ свободного места для установки и сборки.

```bash
prototype/tools/cloud-install.sh
source prototype/tools/env.sh
prototype/tests/check_base.sh
prototype/tools/export.sh
```

Первая команда скачивает и проверяет зависимости, собирает обе библиотеки, импортирует проект и запускает проверку Godot без окна. В новом терминале повторите команду `source`. Для проверки базы нужен доступный в локальной истории коммит `0b98ead`. При неглубоком клоне предварительно получите тег `v0.3.0`.

Экспорт повторяет сборку по необходимости, создаёт файлы лицензий, проверяет проект и экспорт Linux и создаёт ZIP с SHA-256 в `build/probe/archives/`. Для одного пакета укажите `prototype/tools/export.sh Linux` или `prototype/tools/export.sh Windows`. Экспортёр работает в Linux, Windows x64 формируется через MinGW-w64. На машине Windows тот же сценарий можно выполнить внутри Debian 13 в WSL2, поместив копию проекта в файловую систему Linux. Проверка WSL2 и нативная сборка на Windows пока не проводились.

### Повторные запуски

```bash
source prototype/tools/env.sh
prototype/tools/build.sh linux
prototype/tools/import.sh
godot --headless --path prototype -- --test
# При наличии графического сеанса
godot --path prototype
```

Перед первым импортом нужно собрать библиотеку. Скрипт `import.sh` при отсутствии списка расширений записывает в кэш путь к единственному `res://profit.gdextension` до запуска редактора. Это устраняет наблюдавшийся сбой первого импорта при наличии кэша документации Godot. Существующий список скрипт не перезаписывает. Для кадров без рабочего стола выполните после экспорта

```bash
source prototype/tools/env.sh
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1600x900x24' \
  "$PROBE/linux-x64/DirtyProfit.x86_64" --audio-driver Dummy -- --capture="$PROBE/shots"
```

Из каталога распакованной сборки соответствующие команды в PowerShell

```powershell
Start-Process .\DirtyProfit.exe -ArgumentList '--headless --log-file test.log -- --test' -Wait -PassThru
Get-Content .\test.log
.\DirtyProfit.exe --audio-driver Dummy -- --capture="$PWD\shots"
```

Ожидаются строки `PROFIT_TEST rows=24 fields=20 rates=3 fps=4 failures=0` и `PROFIT_CAPTURE failures=0`. Для кадров указывайте абсолютный путь и используйте графический режим. В Linux с настроенным Wine 10 можно запустить те же команды через `wine DirtyProfit.exe` с путём Windows к результатам. Wine в установку среды не включён.

### Проверка цели macOS

```bash
prototype/tools/build.sh mac-arm
prototype/tools/build.sh mac-intel
python3 prototype/tools/verify_macos.py
```

Ожидаются по пять объектов Mach-O на архитектуру, символ `_profit_init` в объекте расширения и две архитектуры в каждом шаблоне. Эта команда не создаёт приложение.

### Воспроизведение ролика

```bash
source prototype/tools/env.sh
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1600x900x24' \
  godot --path prototype --audio-driver Dummy --script "$PWD/prototype/tools/record.gd" \
  --fixed-fps 20 --write-movie "$PROBE/line.avi" --quit-after 427
ffmpeg -i "$PROBE/line.avi" -an -vf format=yuv420p -c:v libx264 \
  -preset fast -crf 15 -movflags +faststart "$PROBE/Demo.mp4"
```

В ролике пропущено ожидание накопления партии. Во время пропуска C++ рассчитывает каждый шаг. Для восстановления исходных спрайтов из кода 0.3 есть `python3 prototype/tools/bake_art.py`. Обычно он не нужен, готовые PNG и метрики включены в ветку.

## Версии и загрузка

| Компонент | Проверенный вариант |
|---|---|
| ОС и C++ | Debian 13 x86_64, g++ 14.2.0-19, C++20 |
| Godot и шаблоны | 4.7.2.stable.official.ed1daf0bf, GL Compatibility |
| godot-cpp | godot-4.5-stable, API 4.5, 64 бита, single, профиль в `native/profile.json` |
| Установка и сборка | Python 3.12.14, SCons 4.9.1, Zig 0.13.0 |
| Windows x64 | MinGW-w64 GCC POSIX 14.2.0, заголовки 12.0.0, binutils 2.44 |
| Визуальные проверки | Xvfb 21.1.16, Mesa 25.0.7, llvmpipe LLVM 19.1.7, Wine 10.0 |
| Контрольная версия | SDL2 2.32.4 |

Скрипты работают без sudo и складывают локальные зависимости в `build/probe/`, библиотеки проекта — в `prototype/bin/`. Редактор той же версии используется после проверки SHA-256. В `tools/` находятся списки хешей 117 файлов godot-cpp, семи пакетов MinGW и восьми файлов экспорта. Версии SCons и Zig заданы в `setup.py`.

Прямое получение шаблонов через downloads.godotengine.org вернуло HTTP 403. В этой среде доступен слой `barichello/godot-ci:4.7.2` для linux/amd64 из Docker Hub, около 1,38 ГБ. SHA-256 слоя и редактора закреплены в `setup.py`. Из слоя извлекаются только проверенные файлы, запуск контейнера не требуется. При наличии сохранённой копии используйте `prototype/tools/cloud-install.sh --layer /путь/к/слою.tar.gz`. Другие источники — PyPI, cdn.jsdelivr.net и deb.debian.org. Сетевые ограничения среды сохранены.

## Постоянная среда Dirty Profit Development

Подготовка проверена в рабочей копии. Публикацию изменений среды выполняет владелец. Скрипту в будущем чате нужна версия репозитория, где уже доступен каталог `prototype/`. До согласования первого push этот каталог доступен в текущей рабочей копии и приложенном Git bundle.

1. В Codex откройте **Settings → Codex Cloud → Environments → Dirty Profit Development → Edit**. В чате настройки среды выберите репозиторий `HsSaab/ZavodGame` и копию с веткой `feature/0.3.1-godot`, когда она станет доступна. Оставьте доступ только к исходному репозиторию и нужным источникам пакетов.
2. В **Scripts → Install script** добавьте команды ниже, сохранив ранее заданные шаги среды.

```bash
set -e
cd /workspace/ZavodGame
if test -x prototype/tools/cloud-install.sh; then
  prototype/tools/cloud-install.sh
fi
```

3. Нажмите **Apply to this chat**. В терминале чата настройки убедитесь, что выбрана нужная ветка, выполните блок ниже. Условие в установщике позволяет сохранить работоспособность веток 0.3, в которых пока нет прототипа.
4. После успешного прогона нажмите **Save for future chats**, дождитесь публикации и повторите проверку в новом чате на той же ветке. Если окружение восстановило только исходники, снова выполните `prototype/tools/cloud-install.sh` в этой копии.

```bash
cd /workspace/ZavodGame
git branch --show-current
source prototype/tools/env.sh
godot --version
test -s prototype/bin/profit.so && test -s prototype/bin/profit.dll
godot --headless --path prototype -- --test
```
