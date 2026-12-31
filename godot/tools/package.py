"""Упаковка проверенных файлов Godot."""
from hashlib import sha256
from pathlib import Path
from subprocess import check_output
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import sys
import struct
import plistlib

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build/probe"
OUT = BUILD / "archives"
VERSION = "0.3.1"
TARGETS = {"Linux": ("DirtyProfit.x86_64", "profit.so"),
           "Windows": ("DirtyProfit.exe", "profit.dll")}


def mac_files():
    with ZipFile(BUILD / "macOS/DirtyProfit.zip") as app:
        files = {f.filename: app.read(f) for f in app.infolist() if not f.is_dir()}
    plist = next(p for p in files if p.endswith(".app/Contents/Info.plist"))
    bundle = plist.split("/Contents/")[0]
    info = plistlib.loads(files[plist])
    if info["CFBundleShortVersionString"] != VERSION:
        raise ValueError("Версия .app")
    exe = bundle + "/Contents/MacOS/" + info["CFBundleExecutable"]
    dylib = next(p for p in files if p.endswith("/profit.dylib"))
    if not files.get(bundle + "/Contents/_CodeSignature/CodeResources"):
        raise ValueError("Отсутствует подпись приложения")
    for name in (exe, dylib):
        header = struct.unpack_from(">12I", files[name])
        if header[:2] != (0xcafebabe, 2) or set(header[2::5]) != {0x0100000C, 0x01000007}:
            raise ValueError("Неполный Universal 2 " + name)
        for idx in (4, 9):
            offset, length = header[idx:idx+2]
            part = memoryview(files[name])[offset:offset+length]
            count = struct.unpack_from("<I", part, 16)[0]
            cmd = 32
            for _ in range(count):
                kind, size = struct.unpack_from("<2I", part, cmd)
                if kind == 0x1d:  # LC_CODE_SIGNATURE
                    pos, n = struct.unpack_from("<2I", part, cmd + 8)
                    if n > 12 and pos + n <= length and part[pos:pos+4] == b"\xfa\xde\x0c\xc0":
                        break
                cmd += size
            else:
                raise ValueError("Нет блока подписи Mach-O " + name)
    if not any(n.endswith(".pck") for n in files):
        raise ValueError("Нет ресурсов игры")
    return files, {exe, dylib}


def pack(system, commit):
    if system == "macOS":
        files, programs = mac_files()
        name = f"DirtyProfit-{VERSION}-macOS-Universal2"
        start = ("Откройте приложение .app на Mac. Это тестовая сборка без сертификата "
                 "Developer ID и нотарификации. Gatekeeper может запретить запуск.")
    else:
        exe, lib = TARGETS[system]
        folder = BUILD / (system.lower() + "-x64")
        if (folder / lib).read_bytes() != (ROOT / "godot/bin" / lib).read_bytes():
            raise ValueError(f"Версия {lib} не совпадает с экспортом")
        name = f"DirtyProfit-{VERSION}-{system}-x64"
        start = ("Запустите DirtyProfit.exe." if system == "Windows" else
                 "Откройте терминал в распакованной папке и выполните ./DirtyProfit.x86_64\n"
                 "Если система не сохранила права, сначала выполните chmod +x DirtyProfit.x86_64\n"
                 "Сборка рассчитана на Linux x86_64 с glibc 2.38 или новее.")
        files = {f: (folder / f).read_bytes() for f in (exe, lib, "DirtyProfit.pck")}
        programs = {exe}
    readme = (f"DIRTY PROFIT  /  {VERSION}  /  {name}   {commit}\n{start}\n\n"
              + (ROOT / "godot/tools/START.txt").read_text(encoding="utf-8"))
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
            entry.external_attr = (0o100755 if f in programs else 0o100644) << 16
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
