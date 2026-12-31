"""Проверка объектных файлов и шаблона macOS без запуска на Mac."""
from pathlib import Path
import struct
import zipfile

BUILD = Path(__file__).resolve().parents[2] / "build/probe"
TARGETS = {"mac-arm": 0x0100000C, "mac-intel": 0x01000007}
UNITS = ("profit", "cpp_classes", "cpp_variant", "gen_classes", "gen_variant")


def verify():
    for name, arch in TARGETS.items():
        for unit in UNITS:
            path = BUILD / name / (unit + ".os")
            obj = path.read_bytes()
            magic, cpu, _, kind = struct.unpack_from("<4I", obj)
            if (magic, cpu, kind) != (0xfeedfacf, arch, 1):
                raise ValueError(f"{path} не является объектным файлом {name}")
            if unit == "profit" and b"_profit_init\0" not in obj:
                raise ValueError("Нет имени точки входа расширения")
            print(f"{name} {unit}: Mach-O object OK")

    with zipfile.ZipFile(BUILD / "data/godot/export_templates/4.7.2.stable/macos.zip") as template:
        for mode in ("release", "debug"):
            binary = f"macos_template.app/Contents/MacOS/godot_macos_{mode}.universal"
            with template.open(binary) as f:
                header = struct.unpack(">12I", f.read(48))
            if header[:2] != (0xcafebabe, 2) or set(header[2::5]) != set(TARGETS.values()):
                raise ValueError(f"В {binary} нет обеих архитектур")
            print(f"{binary}: x86_64 + arm64 OK")
    print("Только компиляция и заголовки. Линковка и запуск .app не проверялись.")


if __name__ == "__main__":
    verify()
