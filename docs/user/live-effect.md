# Live effect

Use `./run-pedal.sh` to start the native Pi pedal, or `./run-pedal.sh --device DEVICE` for another interface. The engine captures mono ALSA audio, processes the active serial pedal board in C, and plays the result through ALSA. Start with `pedal-engine --list-devices`, then run `pedal-engine --input DEVICE --output DEVICE`. The default sample rate is 48 kHz with a 128 frame block. Use `--rate` and `--block` to tune these values.

Run the native UI with `./build/release/pedal-lvgl --live` to control the running engine. Add pedals from the library, drag to reorder, use the settings button on a pedal, and set the clean/effect mix. The board expands as pedals are activated. The `pedalctl` command sends the same changes through the local Unix socket.

The default socket is `$XDG_RUNTIME_DIR/riffline/control.sock`, falling back to `~/.cache/riffline/control.sock`. Set `PEDAL_CONTROL_SOCKET` in all processes to override it. The launcher creates its default runtime directory.

On the ADAC-equipped Pi, use **AUDIO** in the native UI
for hardware output level, output mute, and input gain. Levels are shown in dB
and save automatically for the next launch. This output level is separate from
the effect mix and individual pedal levels. The panel also shows the audio rate,
buffer sizes, and microphone-bias status. It disables hardware controls when
ADAC is unavailable. See the [ADAC setup guide](../../HW/piADAC/RASPBERRY_PI_SETUP.md)
for ranges and persistence details.

On Raspberry Pi hardware, three latching switches on GPIO4/17/27 set their assigned bypass targets from their latched positions. Configure them through **CONTROLS** in the app; see [physical controls](physical-controls.md) for all four encoder mappings, calibration, and Pi testing.
