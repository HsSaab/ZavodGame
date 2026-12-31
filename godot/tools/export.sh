#!/usr/bin/env bash
# Выполнять после setup.py. Экспорт и проверка игры в Linux x86_64.
set -euo pipefail
cd "$(dirname "$0")/../.."
source godot/tools/env.sh
targets=("$@")
if (( ! ${#targets[@]} )); then targets=(Linux Windows); fi
godot/tools/build.sh linux
if [[ " ${targets[*]} " == *" Windows "* ]]; then godot/tools/build.sh windows; fi
godot/tools/import.sh
godot --headless --path godot -- --test
godot --headless --path godot --script "$PWD/godot/tools/licenses.gd"
for platform in "${targets[@]}"; do
  case "$platform" in
    Linux) exe=DirtyProfit.x86_64 ;;
    Windows) exe=DirtyProfit.exe ;;
    *) echo "Укажите Linux или Windows" >&2; exit 2 ;;
  esac
  folder="$PROBE/${platform,,}-x64"
  mkdir -p "$folder"
  godot --headless --path godot --export-release "$platform" "$folder/$exe"
  if [[ "$platform" == Linux ]]; then "$folder/$exe" --headless -- --test; fi
done
python3 godot/tools/package.py "${targets[@]}"
