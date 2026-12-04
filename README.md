# Riffline

Riffline turns a Raspberry Pi, an ADAC audio board, and an 800×480 touchscreen into a standalone guitar pedal board. One native interface controls the signal chain, tuner, audio levels, and four assignable physical dials. The engine uses deterministic C audio processing and runs locally.

The pedal includes Overdrive, Fuzz, Delay, Tremolo, Chorus, Limiter, Noise Gate, and a bundled Octave effect. Add effects from the library, drag to reorder them, tap a cog to change settings, and tap a pedal's LED to bypass it. Global bypass and mix control the whole chain. Settings restore at launch and save when the pedal closes normally.

## Set up the Pi

Use Raspberry Pi OS with a graphical desktop and configure the ADAC board using the [Pi hardware guide](HW/piADAC/RASPBERRY_PI_SETUP.md). The default audio device is `plughw:CARD=sndrpihifiberry,DEV=0`, with a 48 kHz sample rate and 128-frame processing blocks.

Install the build and runtime dependencies:

```sh
sudo apt install build-essential cmake pkg-config git python3 jq \
  libasound2-dev liblilv-dev libjson-c-dev libsdl2-dev
```

From this checkout, build and install the desktop shortcut as the desktop user:

```sh
./scripts/install-pi-desktop.sh --autostart
```

This builds the engine, touchscreen interface, and bundled plugin together, then installs **Riffline** in the desktop, applications menu, and desktop login entries. The first build downloads pinned LVGL v9.6.0 sources. Normal launches use the built binaries and need no network or compiler run. Enable desktop automatic login if the pedal should open after boot.

Launch **Riffline**, or run:

```sh
./run-pedal.sh
```

Escape or the interface's exit button closes the pedal, saves the session, and stops the engine and physical controllers it started. To disable launch at desktop login, run `./scripts/install-pi-desktop.sh --no-autostart`.

## Use the pedal

- **PEDAL LIBRARY** adds effects to the serial signal path. Drag a pedal to reorder it, or down off the board to remove it.
- A pedal's **cog** opens its settings; its **LED** toggles that pedal's bypass.
- **SIGNAL ON/BYPASSED** controls the whole board. **MIX** blends the effects with the clean guitar.
- **TUNER** reads the clean input before effects, using A4 = 440 Hz. Tracking can be disabled independently.
- **AUDIO** adjusts ADAC output volume, mute, and input gain, and saves those hardware settings separately from the effect chain.
- **DIAL 1–4** in pedal settings selects one of four independent encoders; tap **DIAL** beside a parameter to assign it. Each encoder button bypasses its assigned pedal. **CONTROLS** in the library heading assigns the three momentary switches to global bypass, chain positions, or named pedals.

See [physical controls](docs/user/physical-controls.md) for wiring and calibration. The launcher starts physical controllers when their GPIO devices exist; `PEDAL_ENCODER_DISABLED=1` and `PEDAL_FOOTSWITCH_DISABLED=1` disable them individually.

## Noise Gate

Add **NOISE GATE** from the pedal library and place it before drive pedals to suppress quiet input between notes. Set **THRESHOLD** just above the idle noise level, keeping it below softly played notes. **ATTACK** controls how quickly it opens, **HOLD** how long it stays open after the signal drops, and **RELEASE** how smoothly it closes.

Defaults are -45 dBFS threshold, 2 ms attack, 50 ms hold, and 100 ms release. The gate uses 6 dB of hysteresis to reduce chatter and adds no lookahead delay. It quiets gaps between notes; noise present while a note opens the gate remains audible. Put delays and reverbs after the gate to preserve their tails. The tuner continues to analyze clean input before the gate.

## Preview and diagnose

All modes use the same launcher:

```sh
./run-pedal.sh --preview --windowed    # UI preview without audio hardware
./run-pedal.sh --check                # Check the Pi's startup prerequisites
./run-pedal.sh --tuner                # Open directly to the tuner
./run-pedal.sh --device plughw:1,0     # Use another ALSA interface
./run-pedal.sh --headless             # Audio and physical controls without a screen
./run-pedal.sh --headless --no-audio   # Exercise controls and persistence without audio
./run-pedal.sh --rebuild              # Build source changes, then start
./run-pedal.sh --help
```

`--check` checks build outputs and ADAC presence; it does not open audio streams or measure latency. `--no-audio` accepts commands but does not process samples or generate pitch events.

The launcher prints its socket and log paths. The engine, native UI, CLI, and physical controls share the default socket at `$XDG_RUNTIME_DIR/riffline/control.sock`, or `~/.cache/riffline/control.sock` when no runtime directory is set. `XDG_CACHE_HOME` overrides that cache location. Set `PEDAL_CONTROL_SOCKET` in all processes to override the socket.

The CLI is available for setup, debugging, and extra installed LV2 effects:

```sh
./build/release/pedalctl state
./build/release/pedalctl board overdrive,delay,limiter
./build/release/pedalctl config delay time 450
./build/release/pedalctl toggle
./build/release/pedalctl lv2-list
./build/release/pedalctl midi-events
```

The native UI supports the seven built-in effects and bundled Octave plugin. Other compatible mono LV2 effects can be loaded and controlled through the [CLI](docs/user/lv2-plugins.md). Tuner MIDI events are an internal queue, with no physical MIDI output yet.

## Saved settings and logs

| Data | Default location |
| --- | --- |
| Pedal session | `~/.config/riffline/session.json` |
| ADAC mixer settings | `~/.config/riffline/audio.json` |
| Startup and audio log | `~/.local/state/riffline/launcher.log` |

`XDG_CONFIG_HOME` and `XDG_STATE_HOME` override these base directories. Existing `ml-guitar-pedal` session and audio files remain readable; future saves use Riffline's locations. Session writes are atomic. Invalid sessions are rejected before applying settings; an engine-rejected setting triggers restoration of the startup state.

## Build and test

```sh
./scripts/build-pedal.sh
ctest --test-dir build/release --output-on-failure
```

The default CMake build includes the native interface. For engine-only development without SDL/LVGL, use `./scripts/build-pedal.sh --headless`. `RIFFLINE_BUILD_DIR` selects an alternate build directory.

Tests cover DSP and crossfades, tuner/MIDI behavior, LV2 plugins, all four encoder inputs and three configurable switches, mixer-setting validation, the Unix command protocol, session recovery, launcher lifecycle, and native UI controls. Hardware audio quality, analogue round-trip latency, and GPIO operation require testing on the assembled Pi pedal. Earlier Pi deployment evidence is recorded in the hardware guide; these software changes still need an on-device check.

The runtime is in `src/` and `include/`, the native UI in `lvgl_ui/`, and tests in `tests/`. The current KiCad project and fabrication outputs are under `HW/piADAC/`. See the [release audit and recovery guide](docs/dev/release.md), [architecture](docs/dev/architecture.md), the [release roadmap](docs/dev/roadmap.md), and the [portfolio](docs/PORTFOLIO.md).

## Documentation site

```sh
python -m pip install -r docs/requirements.txt
python docs/build_site.py
python -m mkdocs serve -f docs/mkdocs.yml
```

GitHub Actions builds the product and runs CTest on pushes and pull requests. Successful builds on `main` publish the documentation to [GitHub Pages](https://423f26.github.io/project2/).
