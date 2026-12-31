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
    # FAT_MAGIC с двумя срезами, выровненными на страницы 16 КиБ.
    header = bytearray(struct.pack(">II", 0xcafebabe, len(TARGETS)))
    data = bytearray(1 << 14)
    for name, arch in TARGETS.items():
        binary = (BUILD / name / "profit.dylib").read_bytes()
        magic, cpu, subtype, kind = struct.unpack_from("<4I", binary)
        if (magic, cpu, kind) != (0xfeedfacf, arch, 6) or b"_profit_init\0" not in binary:
            raise ValueError(f"Ошибка линковки {name}")
        header.extend(struct.pack(">5I", arch, subtype, len(data), len(binary), 14))
        data.extend(binary)
        data.extend(bytes(-len(data) % (1 << 14)))
    data[:len(header)] = header
    target = BUILD.parents[1] / "godot/bin/profit.dylib"
    target.write_bytes(data)
    target.chmod(0o755)
    print(f"{target} x86_64 + arm64, _profit_init OK")


if __name__ == "__main__":
    verify()
