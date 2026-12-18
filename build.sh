#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
case "$(uname -s)" in
 MINGW*|MSYS*|UCRT*)
 g++ -std=c++20 -O2 -Wall src/main.cpp -o FactoryGrid.exe -lSDL2 -static-libgcc -static-libstdc++
 cp "$MINGW_PREFIX/bin/SDL2.dll" .
 ./FactoryGrid.exe ;;
 *)
 g++ -std=c++20 -O2 -Wall src/main.cpp -o factory -lSDL2
 ./factory ;;
esac
