#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=build/visual-03
mkdir -p "$d"
git archive 0b98ead785bfc37ba09fbd160c5f60f96d26385b src assets | tar -xf - -C "$d"
(
  cd "$d"
  g++ -std=c++20 -O2 src/main.cpp -o original -l:libSDL2-2.0.so.0
  SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./original --test
)
python3 tests/frames.py "$d" "${1:?Укажите папку с PNG из Godot}"
