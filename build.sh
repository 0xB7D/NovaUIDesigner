#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDESIGNER_BUILD_TESTS=OFF
cmake --build build --parallel "${JOBS:-4}"
printf 'Built build/NovaUIDesigner\n'
