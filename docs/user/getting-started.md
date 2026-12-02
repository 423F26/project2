# Getting started

Riffline is one Pi pedal application. Configure the ADAC board using the [Pi setup guide](../../HW/piADAC/RASPBERRY_PI_SETUP.md), install the dependencies listed in the [README](../../README.md), then run:

```sh
./scripts/install-pi-desktop.sh --autostart
./run-pedal.sh
```

Run these as the Pi desktop user. The installer builds the complete product and installs the desktop shortcut and login entry. With automatic desktop login enabled, **Riffline** opens after boot. Closing the native UI saves the session and stops its engine and physical controls.

Open **PEDAL LIBRARY** to add effects, drag to reorder, and tap a cog to adjust a pedal. **TUNER** reads the clean input, **AUDIO** adjusts the ADAC hardware levels, and **DIAL** assigns a parameter to the physical encoder.

For a laptop UI preview, use `./run-pedal.sh --preview --windowed`. For a real audio interface other than ADAC, use `./run-pedal.sh --device DEVICE`. List ALSA devices with `./build/release/pedal-engine --list-devices` after building.

For control and persistence diagnostics without audio hardware:

```sh
./run-pedal.sh --headless --no-audio
```

In another terminal, use `./build/release/pedalctl state` or `./build/release/pedalctl board overdrive,delay`. The CLI finds the same default socket as the launcher. If you override `PEDAL_CONTROL_SOCKET`, export the same value for both. This diagnostic mode does not process audio or generate pitch events. Stop it with Ctrl+C.

Run `./run-pedal.sh --check` to check startup prerequisites, and `./run-pedal.sh --rebuild` after changing source code. See the [native UI guide](../../lvgl_ui/README.md) and [physical controls](physical-controls.md) for details.
