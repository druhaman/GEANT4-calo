#!/usr/bin/env bash
set -eo pipefail
source "$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)/setup_env.sh"
if ! command -v cmake >/dev/null 2>&1; then
  echo "Не найден cmake. Подключите окружение Geant4 или установите CMake." >&2
  exit 1
fi
args=(-S "$SRC" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release
      "-DWITH_GEANT4_UIVIS=${WITH_GEANT4_UIVIS:-ON}")
if [[ -n ${Geant4_DIR:-} ]]; then
  args+=("-DGeant4_DIR=$Geant4_DIR")
fi
if ! cmake "${args[@]}" "$@"; then
  echo "Не удалось настроить сборку. Требуются C++17 и Geant4 11 с данными." >&2
  echo "Если Geant4 установлен вне стандартных путей: GEANT4_ENV=/путь/bin/geant4.sh bash build.sh" >&2
  echo "Другие варианты настройки: README.md и env.local.sh.example." >&2
  exit 1
fi
cmake --build "$BUILD" --parallel "${JOBS:-$(getconf _NPROCESSORS_ONLN)}"
source "$BUILD/runtime-env.sh"
if command -v ldd >/dev/null 2>&1; then
  deps=$(ldd "$BUILD/calo" 2>&1) || { echo "$deps" >&2; exit 1; }
  if [[ $deps == *"not found"* ]]; then
    echo "$deps" >&2
    echo "Не найдены библиотеки. Задайте GEANT4_ENV или GEANT4_PREFIX (см. GUIDE_RU.md)." >&2
    exit 1
  fi
fi
echo "Сборка готова: $BUILD/calo"
