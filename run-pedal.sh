#!/usr/bin/env bash
# One entry point for the Pi pedal, desktop preview, and headless diagnostics.
set -Eeuo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
build_dir="${RIFFLINE_BUILD_DIR:-$root/build/release}"
preview=false
headless=false
no_audio=false
fullscreen=true
check=false
rebuild=false
show_audio=false
show_tuner=false
input="${PEDAL_AUDIO_DEVICE:-plughw:CARD=sndrpihifiberry,DEV=0}"
output="$input"
rate=48000
block=128
usage() {
    cat <<'HELP'
Usage: ./run-pedal.sh [options]
  (no options)       Start the fullscreen Pi pedal on the ADAC interface
  --preview         Try the touchscreen UI without an engine or audio device
  --windowed        Use a desktop window
  --headless        Run the engine and physical controls without the screen
  --no-audio        Run control/session diagnostics without an audio device
  --device DEVICE   Use one ALSA device for capture and playback
  --input DEVICE    Set ALSA capture device
  --output DEVICE   Set ALSA playback device
  --rate HZ         Audio sample rate (default 48000)
  --block FRAMES    Processing block size (default 128)
  --audio-settings  Open the native audio settings panel
  --tuner           Open the native tuner
  --check           Build if needed and check startup prerequisites, then exit
  --rebuild         Rebuild the current source before starting
  --help            Show this help
HELP
}
while (($#)); do
    case "$1" in
        --preview) preview=true ;;
        --headless) headless=true ;;
        --no-audio) no_audio=true ;;
        --windowed) fullscreen=false ;;
        --check) check=true ;;
        --rebuild) rebuild=true ;;
        --audio-settings) show_audio=true ;;
        --tuner) show_tuner=true ;;
        --device|--input|--output|--rate|--block)
            [[ $# -ge 2 && -n "$2" ]] || { echo "Missing value for $1" >&2; exit 2; }
            case "$1" in
                --device) input=$2; output=$2 ;;
                --input) input=$2 ;;
                --output) output=$2 ;;
                --rate) rate=$2 ;;
                --block) block=$2 ;;
            esac
            shift ;;
        --help|-h) usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
    shift
done
if $preview && { $headless || $no_audio; }; then
    echo '--preview cannot be combined with --headless or --no-audio.' >&2; exit 2
fi
if $headless && { $show_audio || $show_tuner; }; then
    echo 'Opening a panel requires the touchscreen UI.' >&2; exit 2
fi
if $show_audio && $show_tuner; then
    echo 'Choose either --audio-settings or --tuner.' >&2; exit 2
fi
[[ "$rate" =~ ^[0-9]+$ && "$block" =~ ^[0-9]+$ ]] || { echo 'Rate and block must be integers.' >&2; exit 2; }
# Reject invalid values before opening an interface or restoring a session.
python3 - "$rate" "$block" <<'PY'
import sys
rate, block = map(int, sys.argv[1:])
if not (8000 <= rate <= 192000 and 16 <= block <= 8192):
    sys.exit('Rate must be 8000–192000 Hz; block must be 16–8192 frames.')
PY

runtime="${XDG_RUNTIME_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}}/riffline"
state="${XDG_STATE_HOME:-$HOME/.local/state}/riffline"
mkdir -p "$runtime" "$state"
chmod 700 "$runtime" "$state"
log="$state/launcher.log"
export PEDAL_CONTROL_SOCKET="${PEDAL_CONTROL_SOCKET:-$runtime/control.sock}"
export RIFFLINE_BUILD_DIR="$build_dir"
engine="$build_dir/pedal-engine"
ctl="$build_dir/pedalctl"
ui="$build_dir/pedal-lvgl"
exec 3>&2
fail() {
    printf '%s\nDetails: %s\n' "$*" "$log" >&3
    printf '%s\n' "$*" >>"$log"
    if ! $headless && ! $check; then
        if command -v zenity >/dev/null; then zenity --error --title=Riffline --text="$*\nDetails: $log" || true
        elif command -v notify-send >/dev/null; then notify-send -u critical Riffline "$*" || true; fi
    fi
    exit 1
}
exec 9>"$runtime/launcher.lock"
if ! flock -n 9; then echo 'Riffline is already running.' >&3; exit 0; fi
if ! $headless && ! $check; then
    [[ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}${SDL_VIDEODRIVER:-}" ]] || fail 'Open Riffline from a graphical desktop, or use --headless.'
fi
required=("$engine" "$ctl" "$build_dir/pedal-audio" "$build_dir/pedal-encoder" "$build_dir/pedal-footswitch" "$build_dir/lv2/pedal-octave.lv2/pedal-octave.so")
if ! $headless; then required+=("$ui"); fi
for binary in "${required[@]}"; do [[ -f "$binary" ]] || rebuild=true; done
if $rebuild; then
    build_arguments=()
    if $headless; then build_arguments+=(--headless); fi
    echo 'Building Riffline…' >&3
    "$root/scripts/build-pedal.sh" "${build_arguments[@]}" >>"$log" 2>&1 || fail 'Riffline could not build. Check the build dependencies in README.md.'
fi
for binary in "${required[@]}"; do [[ -r "$binary" ]] || fail "Build output is missing: $binary"; done
if ! $preview && ! $no_audio && [[ "$input" == *sndrpihifiberry* || "$output" == *sndrpihifiberry* ]]; then
    ready=false
    for ((attempt=0; attempt<60; ++attempt)); do
        if [[ -e /proc/asound/sndrpihifiberry ]]; then ready=true; break; fi
        sleep .5
    done
    $ready || fail 'ADAC is unavailable. Check the HiFiBerry overlay and board, or select another interface with --device.'
fi
if $check; then
    echo "Riffline is ready. Control socket: $PEDAL_CONTROL_SOCKET"
    exit 0
fi
printf 'Riffline control socket: %s\nLog: %s\n' "$PEDAL_CONTROL_SOCKET" "$log" >&3
# Keep one previous launch log instead of allowing it to grow forever.
if [[ -f "$log" ]] && (( $(stat -c %s "$log") > 1048576 )); then mv "$log" "$log.previous"; fi
exec >>"$log" 2>&1
printf '\nRiffline started %s\n' "$(date --iso-8601=seconds)"
export LV2_PATH="$build_dir/lv2:${LV2_PATH:-$HOME/.lv2:/usr/local/lib/lv2:/usr/lib/lv2}"
owned_engine=
owned_ui=
owned_controllers=()
session_ready=false
cleanup() {
    trap '' INT TERM HUP
    for child in "$owned_ui" "${owned_controllers[@]}"; do
        if [[ -n "$child" ]]; then kill "$child" 2>/dev/null || true; wait "$child" 2>/dev/null || true; fi
    done
    if $session_ready; then python3 "$root/scripts/pedal-session.py" save || true; fi
    if [[ -n "$owned_engine" ]]; then kill "$owned_engine" 2>/dev/null || true; wait "$owned_engine" 2>/dev/null || true; fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM HUP
ui_arguments=()
if ! $preview; then
    if ! "$ctl" state >/dev/null 2>&1; then
        engine_arguments=(--rate "$rate" --block "$block")
        if $no_audio; then engine_arguments+=(--no-audio)
        else
            "$build_dir/pedal-audio" restore || true
            engine_arguments+=(--input "$input" --output "$output" --meter)
        fi
        "$engine" "${engine_arguments[@]}" 9>&- 3>&- &
        owned_engine=$!
        ready=false
        for ((attempt=0; attempt<100; ++attempt)); do
            kill -0 "$owned_engine" 2>/dev/null || break
            if "$ctl" state >/dev/null 2>&1; then ready=true; break; fi
            sleep .05
        done
        $ready || fail 'The audio engine could not start.'
        python3 "$root/scripts/pedal-session.py" restore || echo 'Saved session could not be restored; startup settings remain active.'
    fi
    session_ready=true
    if ! $no_audio; then
        if [[ -e "${PEDAL_ENCODER_CHIP:-/dev/gpiochip0}" && "${PEDAL_ENCODER_DISABLED:-0}" != 1 ]]; then
            for number in 1 2 3 4; do
                disabled="PEDAL_ENCODER_${number}_DISABLED"
                [[ "${!disabled:-0}" != 1 ]] || continue
                edges="PEDAL_ENCODER_${number}_EDGES"
                reverse="PEDAL_ENCODER_${number}_REVERSE"
                encoder_arguments=(--index "$number" --chip "${PEDAL_ENCODER_CHIP:-/dev/gpiochip0}" --edges-per-step "${!edges:-${PEDAL_ENCODER_EDGES:-4}}")
                if [[ "${!reverse:-${PEDAL_ENCODER_REVERSE:-0}}" == 1 ]]; then encoder_arguments+=(--reverse); fi
                "$build_dir/pedal-encoder" "${encoder_arguments[@]}" 9>&- 3>&- &
                owned_controllers+=("$!")
            done
        fi
        if [[ -e "${PEDAL_FOOTSWITCH_CHIP:-/dev/gpiochip0}" && "${PEDAL_FOOTSWITCH_DISABLED:-0}" != 1 ]]; then
            for number in 1 2 3; do
                disabled="PEDAL_FOOTSWITCH_${number}_DISABLED"
                [[ "${!disabled:-0}" != 1 ]] || continue
                "$build_dir/pedal-footswitch" --index "$number" --chip "${PEDAL_FOOTSWITCH_CHIP:-/dev/gpiochip0}" 9>&- 3>&- &
                owned_controllers+=("$!")
            done
        fi
    fi
    ui_arguments+=(--live)
fi
if $headless; then
    if [[ -z "$owned_engine" ]]; then fail 'An engine is already running at this socket; use pedalctl to control it.'; fi
    result=0
    wait "$owned_engine" || result=$?
    owned_engine=
    session_ready=false
    ((result == 0)) || fail 'The audio engine stopped unexpectedly.'
else
    if $fullscreen; then ui_arguments+=(--fullscreen); fi
    if $show_audio; then ui_arguments+=(--audio-settings); fi
    if $show_tuner; then ui_arguments+=(--tuner); fi
    "$ui" "${ui_arguments[@]}" 9>&- 3>&- &
    owned_ui=$!
    children=("$owned_ui")
    if [[ -n "$owned_engine" ]]; then children+=("$owned_engine"); fi
    finished=
    result=0
    wait -n -p finished "${children[@]}" || result=$?
    if [[ "$finished" == "$owned_engine" ]]; then
        owned_engine=
        session_ready=false
        fail 'The audio engine stopped unexpectedly.'
    fi
    owned_ui=
    ((result == 0)) || fail 'The native interface stopped unexpectedly.'
fi
