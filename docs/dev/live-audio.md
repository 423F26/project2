# Live audio and control

`pedal-engine` runs the ALSA audio loop and polls a local Unix socket. The command protocol supports `state`, `status`, `clean`, `effect`, `toggle`, `amount N`, `board ID,ID`, `config ID SETTING VALUE`, `lv2-list`, and `lv2-load URI`. A board of `-` clears the active chain. Board IDs must be unique and known to the engine; `amount` ranges from 0 to 1. `pedalctl` sends commands directly. `state` returns JSON, while `status`, `clean`, `effect`, and `toggle` return the mode as plain text. Invalid commands return an `error:` line and a nonzero `pedalctl` exit code. Set `PEDAL_CONTROL_SOCKET` in the engine and each client to change the default socket path.

The native UI, `pedalctl`, encoder, and footswitch communicate directly with the engine over its Unix socket. The native UI controls the seven built-in effects and bundled Octave plugin; other LV2 chains use the CLI. Hardware mixer levels are handled separately by the native UI and `pedal-audio`.

The engine also supports `tuner on`, `tuner off`, and `midi-events`. `state` includes a `tuner` object with note, frequency, cents, confidence, and enabled fields, plus MIDI queue counts. `midi-events` returns and drains queued messages.
