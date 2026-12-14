#!/usr/bin/env bash
# Без аргументов — визуализация; с именем макроса — пакетный режим.
set -eo pipefail
source "$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)/setup_env.sh"
bash "$SRC/build.sh"
source "$BUILD/runtime-env.sh"
cd "$BUILD"
exec ./calo "$@"
