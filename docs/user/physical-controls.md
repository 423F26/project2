# Physical controls

Riffline supports four independent rotary encoders with push buttons and three
latching switches. These are **BCM GPIO numbers**, with physical header pins
shown in parentheses:

| Control | A | B | Button / switch |
| --- | --- | --- | --- |
| Encoder 1 | GPIO10 (19) | GPIO9 (21) | GPIO22 (15) |
| Encoder 2 | GPIO6 (31) | GPIO13 (33) | GPIO5 (29) |
| Encoder 3 | GPIO23 (16) | GPIO24 (18) | GPIO26 (37) |
| Encoder 4 | GPIO8 (24) | GPIO7 (26) | GPIO25 (22) |
| Switch 1 | — | — | GPIO4 (7) |
| Switch 2 | — | — | GPIO17 (11) |
| Switch 3 | — | — | GPIO27 (13) |

Each encoder common and one side of its button connect to ground. Each latching
switch connects its GPIO common contact to ground in its closed position. The controller
uses **inputs with internal pull-ups**, so grounded means closed (bypassed). No supply
connection is needed for bare mechanical contacts. These inputs do not overlap
the ADAC's GPIO2/3 I2C or GPIO18–21 I2S pins.

## Configure in the app

Tap **CONTROLS** in the pedal-library heading to configure the three switches.
Each dropdown can select:

- **UNASSIGNED**: no action.
- **GLOBAL BYPASS**: closed selects clean signal; open selects the effect board.
- **CHAIN POSITION 1–3**: set bypass for whichever pedal currently occupies
  that position; an empty position does nothing.
- A named pedal: set that pedal's bypass, keeping the target when reordered.
  Loaded LV2 plugins also appear in this list.

The defaults are chain positions 1, 2 and 3 respectively. A closed (grounded)
latch bypasses its target; an open latch activates it. Both directions are
debounced. Leaving a switch in position does not repeatedly toggle anything.
The stable physical position is applied at startup, after assigning a new target,
and to chain-position targets after reordering or filling an empty position.
No LED output is driven.

Touchscreen and encoder-button bypass edits still work; the next physical switch
change applies that latch's position again. If multiple switches target the same
pedal, the last applied position wins. Assignments save with the session, while
physical positions are read afresh at startup.

To configure an encoder:

1. Open a pedal's settings using its cog.
2. Select **DIAL 1**, **DIAL 2**, **DIAL 3**, or **DIAL 4**.
3. Tap **DIAL** beside the parameter to assign it to the selected encoder.
4. Turn that encoder to change the parameter. Its button toggles bypass for its
   assigned pedal.

**CLEAR DIAL** clears only the selected encoder. Changing an assignment leaves
the other encoders alone. Unassigned encoders do nothing. Encoders can control
different parameters on the same pedal or parameters on separate pedals.
The settings footer shows the selected encoder's assignment, bypass and online
status. An assigned pedal must be in the chain to affect the sound.

All seven assignments save with the session on normal app exit and restore at
next launch. Sessions from the previous single-encoder version restore their
assignment to **encoder 1**, with encoders 2–4 unassigned and default switches.

## Startup and calibration

`run-pedal.sh` starts four `pedal-encoder` processes and three `pedal-footswitch`
processes when the GPIO devices exist. Each owns only its own pins and releases
them on exit. A missing or busy input disables that controller without stopping
audio or the other controllers. Errors appear in
`~/.local/state/riffline/launcher.log`.

The encoder decoder rejects invalid quadrature jumps and cancels contact bounce.
It defaults to four valid edges per detent and coalesces turns into at most 25
parameter updates per second. Encoder buttons use a 30 ms stable interval;
a button held at startup must be released before a new press can trigger.
Latching switches also require 30 ms of stability, including their initial
position at startup. Switch inputs are sampled every 5 ms. The controllers use Linux's GPIO
character-device v2 API directly; `gpiomon` is no longer required.

Close Riffline before changing these launcher options:

```sh
# Reverse only encoder 3 if clockwise decreases its value.
PEDAL_ENCODER_3_REVERSE=1 ./run-pedal.sh

# Use two transitions per detent for only encoder 2.
PEDAL_ENCODER_2_EDGES=2 ./run-pedal.sh

# Disable an individual controller.
PEDAL_ENCODER_4_DISABLED=1 PEDAL_FOOTSWITCH_2_DISABLED=1 ./run-pedal.sh

# Disable all encoders and switches.
PEDAL_ENCODER_DISABLED=1 PEDAL_FOOTSWITCH_DISABLED=1 ./run-pedal.sh
```

`PEDAL_ENCODER_REVERSE` and `PEDAL_ENCODER_EDGES` set defaults for all four
encoders; the numbered versions override them. `PEDAL_ENCODER_CHIP` and
`PEDAL_FOOTSWITCH_CHIP` override `/dev/gpiochip0` for their respective groups.
The previous `PEDAL_FOOTSWITCH_LINE` override has been replaced by the fixed
three-switch wiring above.

## Test later on the Pi

1. Copy the updated source checkout to the Pi and close any running Riffline.
2. Run `./run-pedal.sh --rebuild` on the Pi to rebuild for its CPU.
3. Assign four parameters using the numbered DIAL selectors. Turn each encoder
   both ways and check that only its assigned parameter changes. Press each
   encoder button to check its assigned pedal's bypass.
4. Configure the switches in **CONTROLS**. Latch each switch into both positions:
   grounded should bypass its target, open should activate it. Leaving it in
   either position should cause no further changes.
5. Reorder the chain to check chain-position targets; named targets should stay
   attached to the named pedal. Reassign a switch without moving it and check
   that the new target follows its position. Close and reopen Riffline with
   switches in both positions to check startup synchronization and saved targets.

If a controller cannot claim its inputs, inspect `gpioinfo` and the launcher log.
GPIO7–10 are also used by SPI0, so encoders 1 and 4 need those pins free from
SPI or other consumers. The software refuses busy lines; it does not change Pi
boot configuration or force another driver to release them. The desktop user
also needs permission to access the selected `/dev/gpiochip*` device.

The laptop build and replay tests validate decoding and command routing. Actual
GPIO edges, wiring, electrical behavior and audio switching still need the Pi.

## CLI and laptop replay tests

For a running pedal:

```sh
./build/release/pedalctl encoder 1 assign delay time
./build/release/pedalctl encoder 2 assign delay feedback
./build/release/pedalctl encoder 3 assign fuzz drive
./build/release/pedalctl encoder 4 assign limiter ceiling
./build/release/pedalctl encoder 4 turn 1
./build/release/pedalctl encoder 4 press
./build/release/pedalctl encoder 4 clear
./build/release/pedalctl switch 1 assign global
./build/release/pedalctl switch 2 assign delay
./build/release/pedalctl switch 3 assign slot-3
./build/release/pedalctl switch 1 set on   # Simulate closed / bypassed
./build/release/pedalctl switch 1 set off  # Simulate open / active
./build/release/pedalctl state
```

Use `switch N assign -` to disable a switch. Legacy unnumbered `encoder` commands
still address encoder 1. Imported LV2 controls can be assigned through the CLI;
continuous, integer, toggle, enumeration and Octave pitch parameters retain their
existing ranges and stepping. Read-only output meters cannot be assigned.

State includes `encoders` (four bindings) and `switches` (three target IDs or null).
`switch_positions` contains three booleans (true = closed) or null before a
controller has reported its initial stable position. Saved position telemetry is
not restored as hardware state. The legacy `encoder` field mirrors encoder 1. Each encoder reports its own
heartbeat, value, active-chain status and assigned pedal bypass.

Build and run local tests without Pi hardware:

```sh
./scripts/build-pedal.sh
ctest --test-dir build/release --output-on-failure
./run-pedal.sh --preview --windowed
```

The `riffline-physical-controls` suite replays turns and button/switch bounce
through all seven controllers into a real no-audio engine, including both latch
directions, startup positions and reassignment. The session suite
checks assignment persistence and old-session migration; the native suite checks
the numbered DIAL selectors and switch dropdowns. Manual replay is also available:
`pedal-encoder --index N --replay FILE` takes `ms A B button_level` records;
`pedal-footswitch --index N --replay FILE` takes `ms switch_level` records.
Levels are 1 for open and 0 for grounded, timestamps must be nondecreasing, and
these replay modes never request GPIO pins.
