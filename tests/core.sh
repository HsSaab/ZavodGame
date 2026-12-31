#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/core
flags=(-std=c++20 -Wall -Wextra -O2 -Isrc)
if [[ "${SANITIZE:-0}" == 1 ]]; then
  flags+=(-O1 -g1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all)
fi
"${CXX:-g++}" "${flags[@]}" tests/core.cpp -o build/core/check
(cd build/core && ./check)
"${CXX:-g++}" "${flags[@]}" tests/storage.cpp -o build/core/storage
(cd build/core && ./storage)
