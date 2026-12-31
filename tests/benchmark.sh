#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=build/benchmark
mkdir -p "$d"
git archive 0b98ead785bfc37ba09fbd160c5f60f96d26385b src | tar -xf - -C "$d"
for version in original current; do
  inc=src
  if [[ "$version" = original ]]; then inc="$d/src"; fi
  g++ -std=c++20 -O2 -I"$inc" tests/benchmark.cpp -o "$d/$version"
done
for version in original current; do
  echo "$version"
  "$d/$version" | tee "$d/$version.log"
done
diff -u <(cut -d' ' -f1-2 "$d/original.log") <(cut -d' ' -f1-2 "$d/current.log")
