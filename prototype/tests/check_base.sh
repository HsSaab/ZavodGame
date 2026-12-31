#!/usr/bin/env bash
# Читаем заголовки непосредственно из опубликованной версии.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=build/probe/baseline
mkdir -p "$d"
git archive 0b98ead785bfc37ba09fbd160c5f60f96d26385b src | tar -xf - -C "$d"
g++ -std=c++20 -Wall -Wextra -I "$d/src" prototype/tests/trace.cpp -o "$d/trace"
"$d/trace" > "$d/observed.csv"
diff -u prototype/tests/baseline.csv.txt "$d/observed.csv"
echo 'OK: 0.3 / 2 x 14400'
