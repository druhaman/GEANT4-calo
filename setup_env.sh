#!/usr/bin/env bash
# Подключается через source из остальных скриптов.
SRC=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
# Необязательные настройки только этого компьютера (не входят в Git/архив).
if [[ -f $SRC/env.local.sh ]]; then
  source "$SRC/env.local.sh" || return 1
fi

# Используем явно выбранную установку или окружение из PATH.
# Если PATH ещё не настроен, ищем обычную установку в стандартных местах.
if [[ -z ${GEANT4_ENV:-} && -z ${GEANT4_PREFIX:-} ]] && ! command -v geant4-config >/dev/null 2>&1; then
  if [[ -n ${Geant4_DIR:-} ]]; then
    if [[ ! -d $Geant4_DIR ]]; then
      echo "Не найден каталог Geant4_DIR: $Geant4_DIR" >&2
      return 1
    fi
    probe=$(cd -- "$Geant4_DIR" && pwd)
    while [[ $probe != / && -n $probe ]]; do
      if [[ -f $probe/bin/geant4.sh ]]; then
        export GEANT4_PREFIX=$probe
        break
      fi
      probe=$(dirname -- "$probe")
    done
  elif [[ -z ${CMAKE_PREFIX_PATH:-} ]]; then
    candidates=()
    while IFS= read -r -d '' script; do
      prefix=$(dirname -- "$(dirname -- "$script")")
      # Conda требует активации окружения, а не source geant4.sh.
      [[ -d $prefix/conda-meta ]] && continue
      candidates+=("$script")
    done < <(find /opt /usr/local "$HOME" -maxdepth 6 \
      \( -name .cache -o -name .git -o -name pkgs -o -name build-local \) -prune -o \
      -type f -name geant4.sh -path '*/bin/geant4.sh' -print0 2>/dev/null)
    if [[ ${#candidates[@]} -eq 1 ]]; then
      export GEANT4_ENV=${candidates[0]}
      export GEANT4_PREFIX=$(dirname -- "$(dirname -- "$GEANT4_ENV")")
      echo "Найден Geant4: $GEANT4_PREFIX"
    elif [[ ${#candidates[@]} -gt 1 ]]; then
      printf 'Найдено несколько установок Geant4:\n' >&2
      printf '  %s\n' "${candidates[@]}" >&2
      echo "Выберите одну через GEANT4_ENV или env.local.sh (см. README.md)." >&2
      return 1
    fi
  fi
fi

BUILD=${BUILD_DIR:-"$SRC/build-local"}
mkdir -p -- "$BUILD"
BUILD=$(cd -- "$BUILD" && pwd)
if [[ $BUILD == "$SRC" ]]; then
  echo "BUILD_DIR должен отличаться от каталога исходников." >&2
  return 1
fi

# Явный путь имеет приоритет. Не выбираем случайную версию из нескольких.
if [[ -n ${GEANT4_ENV:-} ]]; then
  if [[ ! -f $GEANT4_ENV ]]; then
    echo "Не найден скрипт GEANT4_ENV: $GEANT4_ENV" >&2
    return 1
  fi
  source "$GEANT4_ENV" || return 1
  if [[ -z ${GEANT4_PREFIX:-} ]]; then
    export GEANT4_PREFIX=$(dirname -- "$(dirname -- "$(readlink -f -- "$GEANT4_ENV")")")
  fi
elif [[ -n ${GEANT4_PREFIX:-} && -f $GEANT4_PREFIX/bin/geant4.sh && ! -d $GEANT4_PREFIX/conda-meta ]]; then
  source "$GEANT4_PREFIX/bin/geant4.sh" || return 1
elif command -v geant4-config >/dev/null 2>&1; then
  GEANT4_PREFIX=$(geant4-config --prefix) || return 1
  export GEANT4_PREFIX
  [[ -d $GEANT4_PREFIX ]] || return 1
  if [[ -f $GEANT4_PREFIX/bin/geant4.sh && ! -d $GEANT4_PREFIX/conda-meta ]]; then
    source "$GEANT4_PREFIX/bin/geant4.sh" || return 1
  fi
fi

if [[ -n ${GEANT4_PREFIX:-} ]]; then
  export CMAKE_PREFIX_PATH="$GEANT4_PREFIX${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
  for libdir in "$GEANT4_PREFIX/lib" "$GEANT4_PREFIX/lib64"; do
    if [[ -d $libdir ]]; then
      export LD_LIBRARY_PATH="$libdir${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    fi
  done
fi
