#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
case "${1:-app}" in
    app) target=NovaApp; mode=app; if [ "$#" -gt 0 ]; then shift; fi ;;
    showcase) target=NovaShowcase; mode=showcase; shift ;;
    --*) target=NovaShowcase; mode=showcase ;; # preserve existing showcase CLI flags
    *) echo "Usage: sh run.sh [app|showcase]" >&2; exit 1 ;;
esac
if [ ! -x "build/$target" ]; then
    sh ./build.sh "$mode"
fi
exec "./build/$target" "$@"
