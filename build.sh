#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
cp -r assets build/
case "$(uname -s)" in
 MINGW*|MSYS*|UCRT*)
   unzip -p downloads/DirtyProfit-0.3-Windows-x64.zip SDL2.dll > build/SDL2.dll
   dlltool -m i386:x86-64 -d tools/SDL2.def -l build/SDL2.lib
   g++ -std=c++20 -O2 -Wall -Wextra src/main.cpp build/SDL2.lib -o build/DirtyProfit.exe
   exec ./build/DirtyProfit.exe "$@" ;;
 *)
   lib=-lSDL2
   if [[ $(uname -s) == Linux ]] && ! pkg-config --exists sdl2; then lib=-l:libSDL2-2.0.so.0; fi
   g++ -std=c++20 -O2 -Wall -Wextra src/main.cpp -o build/dirty-profit "$lib"
   exec ./build/dirty-profit "$@" ;;
esac
