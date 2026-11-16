# Riffline — Guitar pedal board

A C guitar pedal engine with a dynamic serial board, six built-in effects, LV2 effect loading, a browser control panel, a tuner with internal MIDI note events, and a GPIO footswitch adapter. The built-in effects are Overdrive, Fuzz, Delay, Tremolo, Chorus, and Limiter. The bundled Octave plugin adds pitch shifting. The board grows with the pedals you activate.

The release uses deterministic C DSP and pitch detection. Machine learning, model training, and learned gesture assistance have been removed from scope. See the [release roadmap](docs/dev/roadmap.md) and the [portfolio UML](docs/PORTFOLIO.md#5-uml).

## Project status

The C engine, six built-in effects, serial board controls, browser panel, LV2 import path, tuner, and internal MIDI event queue are implemented. The automated tests cover DSP, tuner, LV2 processing with a local test plugin, and the local command and HTTP protocols. The Pi desktop launcher, ADAC capture/playback, hardware mixer controls, and session restore have been checked on the connected Pi. GPIO footswitch wiring and analogue round-trip latency still need device-level validation. Remaining work includes hardware endurance, analogue latency and audio quality, and follow-up on the recorded user feedback. See the [agile progress tracker](docs/agile/README.md) for acceptance status and upcoming work.

The runtime is in `src/` and `include/`, its tests in `tests/`, and the current KiCad project in `HW/piADAC/`. `HW/production/` holds an earlier fabrication export; use the current files under `HW/piADAC/production/` for the latest board revision.

## Build

On Debian or Raspberry Pi OS, install `cmake`, `pkg-config`, `libasound2-dev`, `liblilv-dev`, `libjson-c-dev`, `jq`, and `curl`. Then:

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j 4
ctest --test-dir build/release --output-on-failure
```

## Documentation

The documentation site is built with MkDocs. To preview the same site locally, install the dependencies and stage the repository files before starting the preview server:

```sh
python -m pip install -r docs/requirements.txt
python docs/build_site.py
python -m mkdocs serve -f docs/mkdocs.yml
```

Open the localhost URL printed by MkDocs. On every push, GitHub Actions builds the C project and runs CTest. On a push to `main`, it also builds the documentation and publishes it to [GitHub Pages](https://423f26.github.io/project2/) after the tests pass.

## Run

On the ADAC-equipped Pi, install the native desktop shortcut and launch on boot:

```sh
./scripts/install-pi-desktop.sh --autostart
```

Run this as the desktop user. With desktop automatic login enabled, **Riffline** opens fullscreen after boot. The desktop shortcut and boot entry both run `run-pedal.sh`, which incrementally builds the current engine, bundled octave plugin, and native UI before launching. It selects the ADAC interface by ALSA card name and restores the previous pedal settings. Closing the UI saves those settings and stops its audio engine. See [Pi setup](HW/piADAC/RASPBERRY_PI_SETUP.md) for the hardware configuration and build dependencies in the [native UI guide](lvgl_ui/README.md).

Use **AUDIO** in the native UI or **Audio** in the browser for ADAC output volume,
mute, and input gain. These hardware levels are separate from pedal mix/levels,
show their dB values, and save automatically between launches.

To start the browser panel and engine together, use one of these scripts from any directory. Both serve the panel at `http://127.0.0.1:8765`; press Ctrl+C to stop both processes. Set `PEDAL_WEB_PORT` if port 8765 is occupied.

```sh
./run-without-audio.sh
./run-with-audio.sh --input plughw:1,0 --output plughw:1,0
```

The first command is a control demo that needs no audio interface. The second processes live audio; replace the ALSA device names with your interface, or omit `--input` and `--output` to use the first detected capture and playback devices. Use `./build/release/pedal-engine --list-devices` to see available devices. The scripts build the C programs if needed.

You can also start each process separately:

```sh
./build/release/pedal-engine --list-devices
./build/release/pedal-engine --input plughw:1,0 --output plughw:1,0
```

In another terminal, from the project root:

```sh
./build/release/pedal-web
```

Open `http://127.0.0.1:8765`. The **Pedal library** lets you add, reorder, configure, and remove effects. **Import effect** lists compatible LV2 effects already installed on the machine. The browser binds to localhost; use an SSH tunnel for remote access: `ssh -L 8765:127.0.0.1:8765 pi-host`.

The tuner analyzes the clean guitar input before the effect chain. It shows the nearest note, frequency, and cents offset in the browser. The engine also queues MIDI note on/off messages when a pitch becomes stable or the signal falls silent. Turn tracking off in the UI, with `pedalctl tuner off`, or at startup with `pedal-engine --no-tuner`.

The engine socket defaults to `/run/guitar-effect.sock`. Set `PEDAL_CONTROL_SOCKET` in both processes to use another path. For a laptop control demo without audio hardware, start the engine with `--no-audio --socket /tmp/guitar-effect.sock` and set `PEDAL_CONTROL_SOCKET=/tmp/guitar-effect.sock` before launching the web server or client.

```sh
./build/release/pedalctl state
./build/release/pedalctl board overdrive,fuzz,delay
./build/release/pedalctl config delay time 450
./build/release/pedalctl amount 0.7
./build/release/pedalctl toggle
./build/release/pedalctl lv2-list
./build/release/pedalctl lv2-load 'http://example.org/plugin-uri'
./build/release/pedalctl tuner on
./build/release/pedalctl midi-events
```

The desktop launcher also starts the physical encoder controller: BCM GPIO23/24
for the dial and GPIO25 for its grounded button. Open a pedal's settings and tap
**DIAL** beside any parameter to assign it; the button toggles bypass for that
pedal. The assignment restores with the session. See [physical controls](docs/user/physical-controls.md).

`pedal-footswitch` uses `gpiomon` from libgpiod to toggle the effect on GPIO 17. See [tuner and MIDI](docs/user/tuner-midi.md), [LV2 installation and import](docs/user/lv2-plugins.md), [live controls](docs/user/live-effect.md), [C architecture](docs/dev/architecture.md), and [LVGL preview](lvgl_ui/README.md).
