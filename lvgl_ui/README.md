# Riffline touchscreen interface

The native 800×480 LVGL/SDL2 interface is the Pi pedal's main control surface. It is built with the engine and bundled Octave plugin by the root CMake project.

```sh
./scripts/build-pedal.sh
./run-pedal.sh
```

Use `./scripts/install-pi-desktop.sh --autostart` for a desktop shortcut and launch at desktop login. The first build fetches pinned LVGL v9.6.0 sources. Launches use the built product; `./run-pedal.sh --rebuild` rebuilds source changes. See the [README](../README.md) for dependencies.

## Preview and connect

```sh
./run-pedal.sh --preview --windowed
./run-pedal.sh --device plughw:1,0 --windowed
./run-pedal.sh --tuner
./run-pedal.sh --audio-settings
```

Preview mode uses local demonstration settings and needs no audio device. For a separately running engine, `./build/release/pedal-lvgl --live` connects to the shared default Unix socket. `PEDAL_CONTROL_SOCKET` overrides its path. A disconnected engine produces **PEDAL DISCONNECTED** in the status bar.

## Board and controls

Open **PEDAL LIBRARY** to add Overdrive, Fuzz, Delay, Tremolo, Chorus, Limiter, Noise Gate, and Octave. The board fits all eight pedals. Drag to reorder, or drag a pedal down to remove it. Tap its cog for settings and its LED for per-pedal bypass. **SIGNAL ON/BYPASSED** toggles the whole chain; **MIX** blends it with clean input. Escape or the exit button closes the product and saves its session.

Choose **DIAL 1–4** in pedal settings, then tap **DIAL** beside a parameter to assign that encoder independently. Its button bypasses the assigned pedal; **CLEAR DIAL** clears only the selected encoder. **CONTROLS** in the library heading configures the three momentary switches. See [physical controls](../docs/user/physical-controls.md).

Other installed LV2 effects use the CLI. The native UI marks an unsupported LV2 chain **USE CLI FOR LV2 CHAIN**, protecting its order from edits made through the eight-pedal view.

## Tuner and audio

**TUNER** displays note, frequency, and cents relative to A4 = 440 Hz. It shows numeric frequency (for example `440.0 Hz`) and pitch offset (for example `12.3 cents FLAT` or `17.4 cents SHARP`). Readings within 5 cents also show **IN TUNE**. It refreshes five times per second while open. Tracking can be switched off independently; tuning keeps audio playing.

**AUDIO** controls ADAC output volume, mute, and input gain and persists changes. These hardware settings are separate from pedal levels and the global mix.

The Limiter ceiling ranges from -36 to 0 dBFS (default -1 dBFS), and release from 5 to 1000 ms (default 80 ms). Attack is immediate, with no lookahead buffer or makeup gain. Once the normal 10 ms control crossfade completes, processed samples respect the ceiling. Global bypass or a dry mix can pass peaks above it. The limiter cannot undo earlier clipping or remove hum.

The Noise Gate has threshold (-80 to 0 dBFS), attack (1–50 ms), hold (0–500 ms), and release (5–1000 ms) controls. Start with its -45 dBFS threshold and raise it just above idle noise. Lower thresholds preserve softer notes. Place it before drive and time-based effects to quiet gaps without cutting echo tails.

## Verification

The root CTest suite runs the native interface against a no-audio engine with SDL's dummy video driver, checking the eight-pedal layout, bypass, Octave, Limiter, Noise Gate settings, numeric tuner frequency and flat/sharp offsets, and encoder assignment. Actual touchscreen, display, audio, and GPIO behavior still need verification on the Pi.
