#!/usr/bin/env bash
set -euo pipefail
engine=$1
ui=$2
ctl=$3
# Exercise the real UI without requiring a desktop or GPU on the test runner.
export SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software
tmp=$(mktemp -d)
engine_pid=
cleanup() {
    if [[ -n "$engine_pid" ]]; then kill "$engine_pid" 2>/dev/null || true; wait "$engine_pid" 2>/dev/null || true; fi
    rm -rf "$tmp"
}
trap cleanup EXIT
export PEDAL_CONTROL_SOCKET="$tmp/control.sock"
"$engine" --no-audio >"$tmp/engine.log" 2>&1 &
engine_pid=$!
for ((attempt=0; attempt<100; ++attempt)); do
    [[ -S "$PEDAL_CONTROL_SOCKET" ]] && break
    kill -0 "$engine_pid" 2>/dev/null || { cat "$tmp/engine.log"; exit 1; }
    sleep .02
done
"$ctl" board overdrive,fuzz,delay,tremolo,chorus,limiter,noise-gate,octave >/dev/null
"$ui" --live --self-test
