"""Локальная установка на Linux x86_64. Не требует прав администратора."""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
import argparse
import json
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from zipfile import ZipFile

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parents[1] / "build" / "probe"
VERSION = "4.7.2.stable"
ENGINE = "8d106cbe6144c2dc7e881d61d2429c1a8a76e6b22ef48bd5e48dcf934953f71e"
# barichello/godot-ci:4.7.2 linux/amd64, слой с редактором и шаблонами.
LAYER = "8d9c0a57444f08dee259493b893b0f90f24875fe54e1b55c925e15a552e0c85b"
TEMPLATES = ROOT / "data/godot/export_templates" / VERSION


def matches(path, digest):
    if not path.is_file():
        return False
    h = sha256()
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest() == digest


def manifest(name):
    return {f.removeprefix("./"): h for h, f in
            (line.split() for line in (TOOLS / name).read_text().splitlines())}


def download(url, output, digest):
    if matches(output, digest):
        return
    output.parent.mkdir(exist_ok=True, parents=True)
    tmp = output.with_suffix(output.suffix + ".part")
    print("Загрузка", output.name)
    subprocess.run(["curl", "-fsSL", "--retry", "4", "--retry-all-errors", url, "-o", str(tmp)], check=True)
    if not matches(tmp, digest):
        raise ValueError(f"Контрольная сумма {output}")
    tmp.replace(output)


def cpp(pair):
    path, checksum = pair
    url = "https://cdn.jsdelivr.net/gh/godotengine/godot-cpp@godot-4.5-stable/"
    download(url + path, ROOT / "cpp" / path, checksum)


def engine(archive):
    want = manifest("templates.sha256")
    editor = ROOT / "bin/godot"
    local = shutil.which("godot")
    if not editor.exists() and local and matches(Path(local), ENGINE):
        editor.symlink_to(local)
    needed = {f"root/.local/share/godot/export_templates/{VERSION}/{f}": (TEMPLATES / f, h)
              for f, h in want.items() if not matches(TEMPLATES / f, h)}
    if not matches(editor, ENGINE):
        needed["usr/local/bin/godot"] = editor, ENGINE
    if not needed:
        return
    if archive is None:
        archive = ROOT / "godot-ci.tar.gz"
        if not matches(archive, LAYER):
            name = "barichello/godot-ci"
            with urllib.request.urlopen("https://auth.docker.io/token?service=registry.docker.io"
                                        "&scope=repository:" + name + ":pull", timeout=60) as reply:
                token = json.load(reply)["token"]
            req = urllib.request.Request(f"https://registry-1.docker.io/v2/{name}/blobs/sha256:{LAYER}",
                                         headers={"Authorization": "Bearer " + token})
            with urllib.request.urlopen(req, timeout=180) as reply, archive.open("wb") as out:
                shutil.copyfileobj(reply, out, length=1024 * 1024)
    if not matches(archive, LAYER):
        raise ValueError("Повреждён слой Godot CI")
    TEMPLATES.mkdir(parents=True, exist_ok=True)
    with tarfile.open(archive, "r|gz", bufsize=1024 * 1024) as tar:
        for entry in tar:
            if entry.name in needed and entry.isfile():
                path, h = needed.pop(entry.name)
                tmp = path.with_suffix(".part")
                with tmp.open("wb") as out:
                    shutil.copyfileobj(tar.extractfile(entry), out)
                if not matches(tmp, h):
                    raise ValueError(path)
                tmp.chmod(0o755 if path == editor or path.name.startswith("linux") else 0o644)
                tmp.replace(path)
    if needed:
        raise ValueError(list(needed))


def github_sources():
    # Те же файлы, что и при установке через CDN. Проверяем каждый файл до
    # использования. Не запускаем загруженный код из непроверенного архива.
    def fetch(url, name):
        path = ROOT / name
        subprocess.run(["curl", "-fsSL", "--retry", "4", "--retry-all-errors",
                        url, "-o", str(path)], check=True)
        return path

    def install(stream, target, digest, execute=False):
        target.parent.mkdir(parents=True, exist_ok=True)
        tmp = target.with_suffix(target.suffix + ".part")
        with tmp.open("wb") as out:
            shutil.copyfileobj(stream, out)
        if not matches(tmp, digest):
            raise ValueError(f"Контрольная сумма {target.name}")
        tmp.chmod(0o755 if execute else 0o644)
        tmp.replace(target)

    sources = manifest("godot-cpp.sha256")
    cpp_dir = ROOT / "cpp"
    tag = "godot-4.5-stable"
    if not all(matches(cpp_dir / f, h) for f, h in sources.items()):
        archive = fetch(f"https://codeload.github.com/godotengine/godot-cpp/zip/refs/tags/{tag}", "cpp.zip")
        with ZipFile(archive) as z:
            for path, digest in sources.items():
                with z.open(f"godot-cpp-{tag}/{path}") as src:
                    install(src, cpp_dir / path, digest)
    url = "https://github.com/godotengine/godot-builds/releases/download/4.7.2-stable/Godot_v4.7.2-stable_"
    editor = ROOT / "bin/godot"
    if not matches(editor, ENGINE):
        with ZipFile(fetch(url + "linux.x86_64.zip", "editor.zip")) as z:
            with z.open("Godot_v4.7.2-stable_linux.x86_64") as src:
                install(src, editor, ENGINE, True)
    templates = manifest("templates.sha256")
    if not all(matches(TEMPLATES / f, h) for f, h in templates.items()):
        with ZipFile(fetch(url + "export_templates.tpz", "templates.tpz")) as z:
            for path, digest in templates.items():
                with z.open(f"templates/{path}") as src:
                    install(src, TEMPLATES / path, digest, path.startswith("linux"))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--layer", type=Path, help="Сохранённый слой Godot CI")
    parser.add_argument("--windows", action="store_true")
    parser.add_argument("--xvfb", action="store_true")
    parser.add_argument("--github", action="store_true", help="Загрузить Godot и шаблоны с GitHub")
    args = parser.parse_args()
    if args.github:
        try:
            github_sources()
        except (subprocess.CalledProcessError, KeyError, ValueError) as err:
            print("Используем резервный источник с теми же SHA-256.", err)
    (ROOT / "bin").mkdir(parents=True, exist_ok=True)
    deps = ROOT / "buildtools"
    if not all((deps / pkg).is_dir() for pkg in ("ziglang-0.13.0.dist-info", "scons-4.9.1.dist-info")):
        subprocess.run([sys.executable, "-m", "pip", "install", "--no-deps", "--target", str(deps),
                        "scons==4.9.1", "ziglang==0.13.0"], check=True)
    with ThreadPoolExecutor(6) as pool:
        list(pool.map(cpp, manifest("godot-cpp.sha256").items()))
    if args.windows:
        dest = ROOT / "mingw"
        for path, digest in manifest("mingw.sha256").items():
            download("https://deb.debian.org/debian/pool/main/" + path, dest / path, digest)
            subprocess.run(["dpkg-deb", "-x", str(dest / path), str(dest)], check=True)
    engine(args.layer)
    if args.xvfb and not shutil.which("Xvfb"):
        pkg = ROOT / "xvfb.deb"
        download("https://deb.debian.org/debian/pool/main/x/xorg-server/"
                 "xvfb_21.1.16-1.3+deb13u4_amd64.deb", pkg,
                 "893d87bf159b6de077a929fc796a73c39f837d45310b2076e3eeebebb80552b6")
        subprocess.run(["dpkg-deb", "-x", str(pkg), str(ROOT / "xvfb")], check=True)
    subprocess.run([str(ROOT / "bin/godot"), "--version"], check=True)


if __name__ == "__main__":
    main()
