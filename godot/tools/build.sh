#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONPATH="$PWD/../../build/probe/buildtools"
python3 -m SCons -j "${JOBS:-2}" target="${1:-linux}"
