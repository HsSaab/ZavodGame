#!/usr/bin/env bash
# У проекта одно расширение. При первом запуске загрузим его до сканирования
# ресурсов, как при повторном открытии проекта с готовым списком Godot.
set -euo pipefail
cd "$(dirname "$0")/../.."
source prototype/tools/env.sh
list=prototype/.godot/extension_list.cfg
if [[ ! -e "$list" ]]; then
  mkdir -p prototype/.godot
  printf '%s\n' 'res://profit.gdextension' > "$list"
fi
godot --headless --path prototype --import
