#!/usr/bin/env bash
# Install script для Dirty Profit Development. Запускается в копии ветки прототипа.
set -euo pipefail
cd "$(dirname "$0")/../.."
source prototype/tools/env.sh
python3 prototype/tools/setup.py --windows --xvfb "$@"
prototype/tools/build.sh linux
prototype/tools/build.sh windows
godot --headless --path prototype --import
godot --headless --path prototype -- --test
