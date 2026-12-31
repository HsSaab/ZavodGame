#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=build/compat
mkdir -p "$d"
git archive 0b98ead785bfc37ba09fbd160c5f60f96d26385b src | tar -xf - -C "$d"
for version in original current; do
  inc=src
  if [[ "$version" = original ]]; then inc="$d/src"; fi
  g++ -Wall -Wextra -std=c++20 -O1 -I"$inc" tests/fixture.cpp -o "$d/$version"
  "$d/$version" write "$d/$version-slots" > "$d/$version.log"
done
"$d/current" read "$d/original-slots" > "$d/read-old.log"
"$d/original" read "$d/current-slots" > "$d/read-new.log"
for name in current read-old read-new; do diff -u "$d/original.log" "$d/$name.log"; done
cat "$d/current.log"
echo "DP03 OK: 0.3 <-> 0.3.1"
