"""Pack only the game, SDL runtime, licenses, and required resources."""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
dist = Path(sys.argv[1])
files = {k: dist/k for k in ("DirtyProfit.exe", "SDL2.dll", "README-SDL.txt")}
files.update({"assets/yard.rgb": root/"assets/yard.rgb", "FONT-LICENSE.txt": root/"FONT-LICENSE.txt", "START.txt": root/"docs/START.txt"})
for name in ["DirtyProfit.exe", "SDL2.dll"]:
    data = files[name].read_bytes()
    pe = struct.unpack_from("<I", data, 60)[0]
    assert data[:2] == b"MZ" and data[pe:pe+6] == b"PE\0\0\x64\x86", name
    if name.endswith(".exe"):
        assert struct.unpack_from("<H", data, pe+24+68)[0] == 2, "GUI required"
    deps = subprocess.check_output(["objdump", "-p", files[name]], text=True, errors="replace")
    names = {line.split()[-1].lower() for line in deps.splitlines() if "DLL Name:" in line}
    print(name, sorted(names))
    if name.endswith(".exe"):
        assert "sdl2.dll" in names
        assert all(n in {"sdl2.dll", "kernel32.dll"} or n.startswith("api-ms-win-crt-") for n in names)
    else:
        assert "sdl3.dll" not in names and b"SDL3.dll" not in data
        for symbol in (root/"tools/SDL2.def").read_text().splitlines()[2:]:
            assert symbol in deps, symbol
assert files["assets/yard.rgb"].stat().st_size == 1280*720*3
archive = root/"downloads/DirtyProfit-0.3-Windows-x64.zip"
archive.parent.mkdir(exist_ok=True)
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as f:
    for name, path in files.items():
        f.writestr(name, path.read_bytes())
with zipfile.ZipFile(archive) as f:
    assert not f.testzip() and set(f.namelist()) == set(files)
    for name, path in files.items():
        assert f.read(name) == path.read_bytes()
digest = hashlib.sha256(archive.read_bytes()).hexdigest()
archive.with_suffix(".zip.sha256").write_text(f"{digest}  {archive.name}\n")
print(archive, archive.stat().st_size, digest)
