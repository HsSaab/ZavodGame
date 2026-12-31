"""Пакеты тестовой линии из уже экспортированных файлов Godot."""
from hashlib import sha256
from pathlib import Path
from subprocess import check_output
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import sys

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build/probe"
OUT = BUILD / "archives"
VERSION = "0.3.1-prototype"
TARGETS = {"Linux": ("DirtyProfit.x86_64", "profit.so"),
           "Windows": ("DirtyProfit.exe", "profit.dll")}


def pack(system, commit):
    exe, lib = TARGETS[system]
    folder = BUILD / (system.lower() + "-x64")
    if (folder / lib).read_bytes() != (ROOT / "prototype/bin" / lib).read_bytes():
        raise ValueError(f"Версия {lib} не совпадает с экспортом")
    name = f"DirtyProfit-{VERSION}-{system}-x64"
    start = ("Запустите DirtyProfit.exe." if system == "Windows" else
             "Откройте терминал в распакованной папке и выполните ./DirtyProfit.x86_64\n"
             "Если система не сохранила права, сначала выполните chmod +x DirtyProfit.x86_64\n"
             "Сборка рассчитана на Linux x86_64 с glibc 2.38 или новее.")
    readme = f"""DIRTY PROFIT  /  0.3.1  /  Технический прототип
{system} x64   {commit}

Распакуйте архив целиком. Оставьте DirtyProfit.pck и {lib} рядом с игрой.
{start}
Нужен графический драйвер с поддержкой OpenGL 3.3. Устанавливать Godot не нужно.

Одна смена с печью, двумя доками и 22 секциями ленты. Игра начинается в цехе.
Сохранения не читаются и не записываются. Старые слоты останутся без изменений.

1. Нажмите 4 для ускорения. Пробел ставит игру на паузу и возобновляет её.
2. За первую минуту с небольшим на скорости x4 накопятся 60 слитков.
3. Откройте «Рынок» и нажмите «Отправить груз». Вернитесь в цех.
4. После погрузки поступит 1 280 р. Заказы руды оплачиваются отдельно.
5. Нажмите на сумму сверху для сверки кассы и резерва за электричество.

Слева в «Снабжении» можно отключить будущие закупки руды.
Клавиши 1, 2, 4 меняют скорость, Esc закрывает окно или открывает меню.
Окна рынка и снабжения оставляют линию в работе. Пробел действует в обоих.
По завершении смены можно начать заново или выйти.
"""
    files = {f: (folder / f).read_bytes() for f in (exe, lib, "DirtyProfit.pck")}
    files.update({"START.txt": readme.encode("utf-8-sig"),
                  "FONT-LICENSE.txt": (ROOT / "FONT-LICENSE.txt").read_bytes(),
                  "GODOT-NOTICES.txt": (BUILD / "GODOT-NOTICES.txt").read_bytes(),
                  "GODOT-CPP-LICENSE.txt": (BUILD / "cpp/LICENSE.md").read_bytes()})
    files["SHA256SUMS.txt"] = "".join(f"{sha256(b).hexdigest()}  {f}\n"
                                    for f, b in files.items()).encode()
    archive = OUT / (name + ".zip")
    with ZipFile(archive, "w") as z:
        for f, data in files.items():
            entry = ZipInfo(name + "/" + f)
            entry.create_system = 3
            entry.external_attr = (0o100755 if f == exe else 0o100644) << 16
            z.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=5)
    with ZipFile(archive) as z:
        for f, data in files.items():
            if z.read(name + "/" + f) != data:
                raise ValueError(f)
    digest = sha256(archive.read_bytes()).hexdigest()
    archive.with_suffix(".zip.sha256").write_text(f"{digest}  {archive.name}\n")
    print(digest, archive.name)


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    revision = check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    for target in sys.argv[1:] or TARGETS:
        pack(target, revision)
