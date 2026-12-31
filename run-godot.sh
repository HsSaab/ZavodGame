#!/usr/bin/env bash
# Первый запуск после установки зависимостей согласно docs/BUILD.md.
set -euo pipefail
cd "$(dirname "$0")"
source godot/tools/env.sh
godot/tools/build.sh linux
godot/tools/import.sh
exec godot --path godot "$@"
