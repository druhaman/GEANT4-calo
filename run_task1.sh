#!/usr/bin/env bash
# Только пункт 1, без расчётов остальных энергий и геометрии 2.
set -eo pipefail
SRC=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
NEV=${1:-2000}
if [[ $# -gt 1 || ! $NEV =~ ^[1-9][0-9]*$ ]]; then
  echo "Использование: bash run_task1.sh [положительное число событий на частицу]" >&2
  exit 2
fi
export BUILD_DIR=${BUILD_DIR:-"$SRC/build-task1"}
source "$SRC/setup_env.sh"
python3 -c 'import numpy, scipy, matplotlib'
bash "$SRC/build.sh"
source "$BUILD/runtime-env.sh"
cd "$BUILD"
sed -i "s|^/control/alias nev .*|/control/alias nev $NEV|" task1_only.mac
echo "Только пункт 1: e- и pi-, 15 ГэВ, по $NEV событий..."
if ! ./calo task1_only.mac -t "${CALO_THREADS:-2}" >task1_only.log 2>&1; then
  tail -n 30 task1_only.log >&2
  exit 1
fi
python3 "$SRC/analysis/analyze.py" --data out --res "$SRC/results/task1" --task1-only
echo "Полный журнал: $BUILD/task1_only.log"
