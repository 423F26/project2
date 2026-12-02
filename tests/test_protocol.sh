#!/usr/bin/env bash
set -euo pipefail
engine=$1
control=$2
encoder=$3
tmp=$(mktemp -d)
engine_pid=
cleanup() {
  if [[ -n $engine_pid ]]; then kill "$engine_pid" 2>/dev/null || true; wait "$engine_pid" 2>/dev/null || true; fi
  rm -rf "$tmp"
}
trap cleanup EXIT
if "$engine" --rate 7999 --no-audio >"$tmp/invalid-rate" 2>&1; then exit 1; fi
if "$engine" --block 0 --no-audio >"$tmp/invalid-block" 2>&1; then exit 1; fi
export PEDAL_CONTROL_SOCKET="$tmp/pedal.sock"
"$engine" --no-audio --socket "$PEDAL_CONTROL_SOCKET" >"$tmp/engine.log" 2>&1 &
engine_pid=$!
for i in {1..100}; do [[ -S $PEDAL_CONTROL_SOCKET ]] && break; sleep .02; done
[[ -S $PEDAL_CONTROL_SOCKET ]]
"$control" state | jq -e '.pedals == ["overdrive"] and .enabled == true'
"$control" encoder assign fuzz drive | jq -e '.encoder.pedal == "fuzz" and .encoder.parameter == "drive" and .encoder.online == false'
"$control" config fuzz drive 30 >/dev/null
cat > "$tmp/encoder.events" <<'EVENTS'
0 1 1 1
1 0 1 1
2 1 1 1
3 0 1 1
4 0 0 1
5 1 0 1
6 1 1 1
100 1 1 0
105 1 1 1
110 1 1 0
145 1 1 0
200 1 1 0
210 1 1 1
245 1 1 1
EVENTS
"$encoder" --replay "$tmp/encoder.events"
"$control" state | jq -e '.settings.fuzz.drive == 31 and .available.fuzz.bypassed == true and .available.overdrive.bypassed == false and .enabled == true'
sed -n '1,7p' "$tmp/encoder.events" > "$tmp/turn.events"
"$encoder" --reverse --replay "$tmp/turn.events"
"$control" state | jq -e '.settings.fuzz.drive == 30'
"$encoder" --edges-per-step 2 --replay "$tmp/turn.events"
"$control" state | jq -e '.settings.fuzz.drive == 32'
"$control" encoder press >/dev/null
"$control" encoder heartbeat >/dev/null
"$control" state | jq -e '.encoder.online == true and .available.fuzz.bypassed == false'
"$control" encoder disconnect >/dev/null
for arguments in 'encoder assign fuzz unknown' 'encoder assign fuzz drive extra' 'encoder assign absent drive' 'encoder turn 1.5' 'encoder turn nan' 'encoder turn 1001'; do
    if "$control" $arguments >"$tmp/invalid" 2>&1; then exit 1; fi
done
"$control" encoder clear | jq -e '.encoder.pedal == null and .encoder.online == false'
if "$control" encoder press >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" board limiter | jq -e '.pedals == ["limiter"] and .settings.limiter.ceiling == -1'
"$control" config limiter ceiling -6 | jq -e '.settings.limiter.ceiling == -6'
"$control" config limiter release 120 | jq -e '.settings.limiter.release == 120'
if "$control" config limiter ceiling 1 >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" board noise-gate,limiter | jq -e '.pedals == ["noise-gate","limiter"] and .settings["noise-gate"].threshold == -45'
"$control" config noise-gate threshold -50 | jq -e '.settings["noise-gate"].threshold == -50'
"$control" config noise-gate attack 4 | jq -e '.settings["noise-gate"].attack == 4'
"$control" config noise-gate hold 80 | jq -e '.settings["noise-gate"].hold == 80'
"$control" config noise-gate release 150 | jq -e '.settings["noise-gate"].release == 150'
if "$control" config noise-gate threshold -81 >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" state | jq -e '.settings["noise-gate"].threshold == -50'
"$control" board fuzz,delay | jq -e '.pedals == ["fuzz","delay"]'
"$control" config delay time 450 | jq -e '.settings.delay.time == 450'
"$control" bypass fuzz on | jq -e '.available.fuzz.bypassed == true and .pedals == ["fuzz","delay"]'
"$control" board delay,fuzz | jq -e '.available.fuzz.bypassed == true'
"$control" bypass fuzz off | jq -e '.available.fuzz.bypassed == false'
if "$control" bypass missing on >"$tmp/invalid" 2>&1; then exit 1; fi
if "$control" bypass fuzz perhaps >"$tmp/invalid" 2>&1; then exit 1; fi
if "$control" bypass fuzz on extra >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" board fuzz,delay > /dev/null
if "$control" config delay time 2000 >"$tmp/invalid" 2>&1; then exit 1; fi
if "$control" board fuzz,fuzz >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" state | jq -e '.pedals == ["fuzz","delay"] and .settings.delay.time == 450'
"$control" board - | jq -e '.pedals == []'
if "$control" slots fuzz,- >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" lv2-list | jq -e 'any(.plugins[]; .uri == "https://example.org/c-pedal/test-gain")'
if "$control" lv2-load https://example.org/c-pedal/missing >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" state | jq -e '.tuner.enabled == true and .tuner.note == null and .midi.queued == 0'
"$control" tuner off | jq -e '.tuner.enabled == false'
"$control" tuner on | jq -e '.tuner.enabled == true'
"$control" midi-events | jq -e '.events == [] and .dropped == 0'
"$control" amount 0.7 | jq -e '(.amount - 0.7 | abs) < 0.000001'
if "$control" amount 1.1 >"$tmp/invalid" 2>&1; then exit 1; fi
"$control" state | jq -e '(.amount - 0.7 | abs) < 0.000001'
"$control" clean | grep -qx clean
"$control" state | jq -e '.enabled == false'
"$control" effect | grep -qx effect

# Exercise imported effects through the same socket used by the native UI.
"$control" lv2-load https://example.org/c-pedal/test-gain | jq -e '.available["lv2-1"].settings.gain == 0.5'
"$control" board lv2-1 | jq -e '.pedals == ["lv2-1"]'
"$control" config lv2-1 gain 0.25 | jq -e '(.settings["lv2-1"].gain - 0.25 | abs) < 0.000001'
"$control" encoder assign lv2-1 gain | jq -e '.encoder.pedal == "lv2-1" and .encoder.parameter == "gain"'
"$control" bypass lv2-1 on | jq -e '.available["lv2-1"].bypassed == true'
for arguments in 'config lv2-1 gain 2' 'board lv2-1,lv2-1' 'board missing'; do
    if "$control" $arguments >"$tmp/invalid" 2>&1; then exit 1; fi
done
"$control" state | jq -e '.pedals == ["lv2-1"] and (.settings["lv2-1"].gain - 0.25 | abs) < 0.000001 and .available["lv2-1"].bypassed == true'
