#!/usr/bin/env bash
# Install script для Dirty Profit Development. Запускается в копии ветки игры.
set -euo pipefail
cd "$(dirname "$0")/../.."
source godot/tools/env.sh
python3 godot/tools/setup.py --windows --xvfb "$@"
godot/tools/build.sh linux
godot/tools/build.sh windows
godot/tools/import.sh
godot --headless --path godot -- --test
