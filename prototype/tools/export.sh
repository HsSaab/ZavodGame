#!/usr/bin/env bash
# Выполнять после setup.py. Экспорт и проверка прототипа в Linux x86_64.
set -euo pipefail
cd "$(dirname "$0")/../.."
source prototype/tools/env.sh
targets=("$@")
if (( ! ${#targets[@]} )); then targets=(Linux Windows); fi
prototype/tools/build.sh linux
if [[ " ${targets[*]} " == *" Windows "* ]]; then prototype/tools/build.sh windows; fi
godot --headless --path prototype --import
godot --headless --path prototype -- --test
godot --headless --path prototype --script "$PWD/prototype/tools/licenses.gd"
for platform in "${targets[@]}"; do
  case "$platform" in
    Linux) exe=DirtyProfit.x86_64 ;;
    Windows) exe=DirtyProfit.exe ;;
    *) echo "Укажите Linux или Windows" >&2; exit 2 ;;
  esac
  folder="$PROBE/${platform,,}-x64"
  mkdir -p "$folder"
  godot --headless --path prototype --export-release "$platform" "$folder/$exe"
  if [[ "$platform" == Linux ]]; then "$folder/$exe" --headless -- --test; fi
done
python3 prototype/tools/package.py "${targets[@]}"
