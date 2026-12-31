"""Медиана запуска первого кадра и выхода. Linux, Xvfb, программное OpenGL."""
from pathlib import Path
from statistics import median
import os
import subprocess
import tarfile
import time

root = Path(__file__).resolve().parents[1]
old = root / "build/benchmark/sdl"
old.mkdir(parents=True, exist_ok=True)
version = "0b98ead785bfc37ba09fbd160c5f60f96d26385b"
with subprocess.Popen(["git", "archive", version, "src", "assets"], cwd=root,
                      stdout=subprocess.PIPE) as proc:
    with tarfile.open(fileobj=proc.stdout, mode="r|") as archive:
        archive.extractall(old, filter="data")
    if proc.wait():
        raise RuntimeError("git archive")
source = old / "src/main.cpp"
text = source.read_text()
assert text.count("SDL_Delay(12);") == 1
source.write_text(text.replace("SDL_Delay(12);", "run = false;"))
subprocess.run(["g++", "-std=c++20", "-O2", "src/main.cpp", "-o", "app",
                "-l:libSDL2-2.0.so.0"], cwd=old, check=True)

godot = root / "build/probe/linux-x64/DirtyProfit.x86_64"
commands = {"0.3": [old / "app"], "0.3.1": [godot, "--audio-driver", "Dummy", "--quit-after", "1"]}
results = {v: [] for v in commands}
os.environ.update(LIBGL_ALWAYS_SOFTWARE="1", SDL_AUDIODRIVER="dummy", XDG_DATA_HOME=str(old / "userdata"))
for i in range(6):
    for version, args in commands.items():
        t = time.perf_counter()
        with subprocess.Popen(args, cwd=args[0].parent, stdout=subprocess.DEVNULL) as child:
            _, status, usage = os.wait4(child.pid, 0)
            child.returncode = os.waitstatus_to_exitcode(status)
            elapsed = time.perf_counter() - t
            if child.returncode:
                raise RuntimeError(child.returncode)
        if i:
            results[version].append((elapsed * 1000, usage.ru_maxrss / 1024))
for version, runs in results.items():
    ms, rss = zip(*runs)
    print(f"{version} n={len(ms)} time_ms={median(ms):.1f} peak_MiB={median(rss):.1f}")
