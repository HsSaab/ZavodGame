#!/usr/bin/env bash
# Кросс-компиляция в Debian, для запуска .app используется отдельный macOS runner.
set -euo pipefail
cd "$(dirname "$0")/../.."
source godot/tools/env.sh
export ZIG_GLOBAL_CACHE_DIR="$PROBE/zig-cache"
for pair in mac-arm:aarch64 mac-intel:x86_64; do
  target=${pair%:*}
  arch=${pair#*:}
  godot/tools/build.sh "$target"
  export ZIG_LOCAL_CACHE_DIR="$PROBE/$target/cache"
  "$PROBE/buildtools/ziglang/zig" c++ -target "$arch-macos" -dynamiclib -Wl,-headerpad,0x1000 \
    -Wl,-install_name,@rpath/profit.dylib -o "$PROBE/$target/profit.dylib" \
    "$PROBE/$target/"{cpp_classes,cpp_variant,gen_classes,gen_variant,profit}.os
done
python3 godot/tools/verify_macos.py
