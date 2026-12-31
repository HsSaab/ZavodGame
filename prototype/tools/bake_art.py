#!/usr/bin/env python3
"""Спрайты стартовой линии из процедурного рендера 0.3. Нужны Python 3 и C++20."""

import os
from pathlib import Path
import re
import struct
import subprocess
from tempfile import TemporaryDirectory
import zlib

TOOLS = Path(__file__).resolve().parent
SRC = TOOLS.parents[1] / "src"
ART = TOOLS.parent / "art"


def static_layers():
    # Убираем динамические слои только во временной копии рендера.
    # Если 0.3 изменилась, проверим границы слоёв до перезаписи PNG.
    source = (SRC / "art.h").read_text(encoding="utf-8")
    for before, after in (
        ("tint(0, 61, X, 530, 0x182338, shade);", "(void)shade;"),
        ('center(x + 46, y + 22, v.built ? "ВЫКЛ" : "+ ", v.built ? gold : muted);', ""),
        ("center(x + 46, y, pad(j % 5 + 1), v.on ? cream : muted);", ""),
    ):
        if source.count(before) != 1:
            raise ValueError(f"Изменилась отрисовка 0.3, проверьте слой: {before}")
        source = source.replace(before, after)
    # Порты и шкала прогресса рисуются в игре поверх корпуса.
    ports = source.index("  for (int p = 0; p < 4 + v.channels(); p++) {")
    return source[:ports] + source[source.index("\n}\nvoid lane(", ports):]


def chunk(name, data):
    return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))


def png(width, height, rgba):
    stride = 4 * width
    if len(rgba) != stride * height:
        raise ValueError("Неполный кадр")
    rows = b"".join(b"\0" + rgba[i:i + stride] for i in range(0, len(rgba), stride))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def bake_font():
    # Исходные маски DejaVu Sans Condensed Bold и их ширины, без подмены шрифта.
    source = (SRC / "font.h").read_text(encoding="utf-8")
    glyphs = [bytes(map(int, row.split(","))) for row in re.findall(r"{([0-9,]+)}", source)]
    if len(glyphs) != 194 or any(len(g) != 361 for g in glyphs):
        raise ValueError("Изменился формат шрифта")
    w, h = 16 * 18, 13 * 20
    atlas = bytearray(b"\xff\xff\xff\x00" * w * h)
    for i, glyph in enumerate(glyphs):
        for j, a in enumerate(glyph[1:]):
            x, y = i % 16 * 18 + j % 18, i // 16 * 20 + j // 18
            atlas[4 * (y * w + x) + 3] = a
    (ART / "font.png").write_bytes(png(w, h, atlas))
    widths = [g[0] for g in glyphs]
    (ART / "metrics.gd").write_text(f"# Из src/font.h, bake_art.py\nextends RefCounted\nconst WIDTH = {widths}\n", encoding="utf-8")


def main():
    with TemporaryDirectory() as work:
        directory = Path(work)
        (directory / "layers.h").write_text(static_layers(), encoding="utf-8")
        exe = directory / ("bake.exe" if os.name == "nt" else "bake")
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O2",
                        "-I", str(directory), "-I", str(SRC), str(TOOLS / "bake_art.cpp"),
                        "-o", str(exe)], check=True)
        subprocess.run([str(exe)], cwd=work, check=True)
        ART.mkdir(exist_ok=True)
        bake_font()
        with (directory / "sprites.rgba").open("rb") as stream:
            while line := stream.readline():
                name, w, h = line.decode("ascii").split()
                width, height = int(w), int(h)
                data = png(width, height, stream.read(width * height * 4))
                (ART / f"{name}.png").write_bytes(data)


if __name__ == "__main__":
    main()
