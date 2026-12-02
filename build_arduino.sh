#!/usr/bin/env bash
# Compiles examples/NurExample against the library in this repo.
# Env: FQBN (default arduino:avr:pro), LINT=1 to also run arduino-lint for Library Manager.
set -euo pipefail
. "$(dirname "$0")/docker/common.sh"

run_in_docker arduino '
    arduino-cli compile --library /work --fqbn "$FQBN" --output-dir build/arduino examples/NurExample
    if [ "$LINT" = 1 ]; then
        # Lint a copy without local build output, which would trip the .exe rule.
        mkdir -p /tmp/NurMicroApi
        tar -C /work --exclude=./build --exclude=./.git -cf - . | tar -C /tmp/NurMicroApi -xf -
        arduino-lint --library-manager submit --compliance strict /tmp/NurMicroApi
    fi
' -e FQBN="${FQBN:-arduino:avr:pro}" -e LINT="${LINT:-0}"
