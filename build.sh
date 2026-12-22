#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
case "$(uname -s)" in
 MINGW*|MSYS*|UCRT*)
 g++ -std=c++20 -O2 -Wall src/main.cpp -o DirtyProfit.exe -lSDL2 -static-libgcc -static-libstdc++
 cp "$MINGW_PREFIX/bin/SDL2.dll" .
 if [[ -f "$MINGW_PREFIX/bin/SDL3.dll" ]]; then cp "$MINGW_PREFIX/bin/SDL3.dll" .; fi
 ./DirtyProfit.exe ;;
 *)
 mkdir -p build
 cp -r assets build/
 lib=-lSDL2
 if [[ $(uname -s) == Linux ]] && ! pkg-config --exists sdl2; then lib=-l:libSDL2-2.0.so.0; fi
 g++ -std=c++20 -O2 -Wall src/main.cpp -o build/dirty-profit "$lib"
 ./build/dirty-profit "$@" ;;
esac
