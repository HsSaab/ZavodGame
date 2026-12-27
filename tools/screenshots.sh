#!/usr/bin/env bash
# Runs on PPM files produced by DirtyProfit --test.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=preview/0.3
mkdir -p "$dest"
i=1
for name in menu paper start melting project institute shipping summary route3 detail combiner recipe logistics choice dispatch heat power accounts month; do
  target=$(printf '%s/%02d-%s' "$dest" "$i" "$name")
  if [[ "$name" == menu ]]; then
    convert "$name.ppm" -strip -sampling-factor 4:4:4 -quality 94 "$target.jpg"
  else
    convert "$name.ppm" -strip -define png:compression-level=9 "$target.png"
  fi
  i=$((i+1))
done
