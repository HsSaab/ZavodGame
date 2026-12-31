"""Сравнить кадры Godot с сырым выводом теста SDL2 версии 0.3."""
from pathlib import Path
import sys
from PIL import Image, ImageChops, ImageDraw

source, actual = map(Path, sys.argv[1:])
frames = sorted(source.glob("*.ppm"))
if len(frames) != 19 or len(list(actual.glob("*.png"))) != 19:
    raise SystemExit("Ожидалось ровно 19 пар кадров")
for ref in frames:
    old = Image.open(ref).convert("RGB")
    new = Image.open(actual / (ref.stem + ".png")).convert("RGB")
    if old.size != (1280, 720) or old.size != new.size:
        raise SystemExit(f"{ref.stem}: неверный размер")
    delta = ImageChops.difference(old, new)
    if ref.stem == "menu":
        # В правом нижнем углу появился номер версии 0.3.1.
        ImageDraw.Draw(delta).rectangle((1168, 680, 1266, 699), fill=(0, 0, 0))
    maximum = max(hi for _, hi in delta.getextrema())
    print(ref.stem, "max_rgb_delta", maximum)
    if maximum > 2:
        raise SystemExit(f"{ref.stem}: расхождение с 0.3")
