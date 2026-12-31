# Выполняется через source из корня репозитория.
export PROBE="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)/build/probe"
export XDG_DATA_HOME="$PROBE/data"
export XDG_CONFIG_HOME="$PROBE/config"
export XDG_CACHE_HOME="$PROBE/cache"
export PATH="$PROBE/bin:$PROBE/xvfb/usr/bin:$PATH"
mkdir -p "$XDG_DATA_HOME" "$XDG_CONFIG_HOME" "$XDG_CACHE_HOME" "$PROBE/bin"
