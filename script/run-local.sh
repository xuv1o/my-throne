#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
binary=${MY_THRONE_BINARY:-"$root/build/Throne"}
if [[ ! -x "$binary" ]]; then
    echo "Build Throne before starting the local checkout." >&2
    exit 1
fi
exec "$binary" --data-dir "$root/.local-throne" "$@"
