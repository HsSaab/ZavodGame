#!/usr/bin/env bash
# Выполнять после setup.py. Экспорт и проверка игры в Linux x86_64.
set -euo pipefail
cd "$(dirname "$0")/../.."
source godot/tools/env.sh
targets=("$@")
if (( ! ${#targets[@]} )); then targets=(Linux Windows macOS); fi
godot/tools/build.sh linux
if [[ " ${targets[*]} " == *" Windows "* ]]; then godot/tools/build.sh windows; fi
if [[ " ${targets[*]} " == *" macOS "* ]]; then godot/tools/macos.sh; fi
godot/tools/import.sh
godot --headless --path godot -- --test
godot --headless --path godot --script "$PWD/godot/tools/licenses.gd"
for platform in "${targets[@]}"; do
  folder="$PROBE/${platform,,}-x64"
  case "$platform" in
    Linux) exe=DirtyProfit.x86_64 ;;
    Windows) exe=DirtyProfit.exe ;;
    macOS) exe=DirtyProfit.zip; folder="$PROBE/macOS" ;;
    *) echo "Укажите Linux, Windows или macOS" >&2; exit 2 ;;
  esac
  mkdir -p "$folder"
  godot --headless --path godot --export-release "$platform" "$folder/$exe"
  if [[ "$platform" == Linux ]]; then "$folder/$exe" --headless -- --test; fi
done
python3 godot/tools/package.py "${targets[@]}"
