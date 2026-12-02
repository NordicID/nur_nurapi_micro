#!/usr/bin/env bash
# Cross-compiles WinMicroTest as a 64-bit Windows executable into build/x64.
set -euo pipefail
. "$(dirname "$0")/docker/common.sh"

TRIPLET=x86_64-w64-mingw32
OUT=build/x64
run_in_docker mingw "set -e
    cmake -S WinMicroTest -B $OUT -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=$TRIPLET-gcc \
        -DCMAKE_FIND_ROOT_PATH=/usr/$TRIPLET -DCMAKE_EXE_LINKER_FLAGS=-static
    cmake --build $OUT"
