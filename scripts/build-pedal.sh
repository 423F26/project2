#!/usr/bin/env bash
# Build the complete product in one CMake tree; headless is for diagnostics/CI.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
ui=ON
case "${1:-}" in
    '') ;;
    --headless) ui=OFF ;;
    *) echo "Usage: $0 [--headless]" >&2; exit 2 ;;
esac
[[ $# -le 1 ]] || exit 2
build_dir="${RIFFLINE_BUILD_DIR:-$root/build/release}"
cmake -S "$root" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release -DRIFFLINE_BUILD_UI="$ui" \
    -DFETCHCONTENT_UPDATES_DISCONNECTED=ON
cmake --build "$build_dir" --parallel "${PEDAL_BUILD_JOBS:-2}"
