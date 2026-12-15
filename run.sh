#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ -x build/NovaUIDesigner ]] || bash build.sh
exec build/NovaUIDesigner "$@"
