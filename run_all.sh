#!/usr/bin/env bash
# Сборка -> моделирование -> анализ. Linux и WSL.
set -eo pipefail
SRC=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
NEV=${1:-2000}
if [[ $# -gt 1 || ! $NEV =~ ^[1-9][0-9]*$ ]]; then
  echo "Использование: bash run_all.sh [положительное число событий]" >&2
  exit 2
fi
source "$SRC/setup_env.sh"
# Проверяем анализ до длительного моделирования.
python3 -c 'import numpy, scipy, matplotlib' || {
  echo "Для анализа нужны Python 3, numpy, scipy и matplotlib (см. GUIDE_RU.md)." >&2
  exit 1
}
bash "$SRC/build.sh"
source "$BUILD/runtime-env.sh"
cd "$BUILD"
sed -i "s|^/control/alias nev .*|/control/alias nev $NEV|" task1.mac task2.mac
for task in task1 task2; do
  echo "Моделирование $task ($NEV событий на точку)..."
  if ! ./calo "$task.mac" >"$task.log" 2>&1; then
    tail -n 30 "$task.log" >&2
    echo "Ошибка моделирования. Полный журнал: $BUILD/$task.log" >&2
    exit 1
  fi
done
python3 "$SRC/analysis/analyze.py" --data out --res "$SRC/results"
echo "Готово. Таблицы: $SRC/results/RESULTS.md, графики: $SRC/results/*.png"
