# C pedal architecture

`src/engine.c` owns ALSA capture/playback, the local command socket, and JSON state. `src/dsp.c` implements six built-in effects and serial board transitions. `src/lv2.c` uses Lilv to discover and process compatible LV2 effects, including the bundled Octave plugin. `src/socket_client.c` is shared by `pedalctl`, `pedal-web`, `pedal-footswitch`, and `pedal-encoder`. `web/index.html` is the browser control panel. `lvgl_ui/` provides the native controls deployed on the Pi desktop and an optional audio-free preview.

`src/tuner.c` analyzes the dry input with a downsampled pitch detector before the effect chain. `src/midi.c` provides a bounded channel-voice MIDI queue. The tuner emits note on/off messages into that queue; clients can drain it through the local socket.

The active board is an ordered list of pedal IDs. The engine crossfades when the board or settings change. The browser sends JSON to a localhost C HTTP adapter, which translates it to the engine's Unix socket protocol.

The native UI also uses the Unix socket. The launcher restores and saves the
session through `scripts/pedal-session.py`. Hardware mixer controls use
`src/audio_settings.c` from the UI processes, outside the engine's audio thread.
The GPIO encoder changes an assigned parameter and toggles per-pedal bypass;
the footswitch adapter controls global bypass. Device-level switch and encoder
checks remain separate from simulated-input tests.

The release scope uses deterministic DSP and pitch detection. It has no model
training, ML inference, or learned effect-assistance requirement. See the
[release roadmap](roadmap.md).

## UML data model

![UML class diagram of the C engine's data structures](../diagrams/riffline-uml.svg)

Reviewed **2026-11-16** against `include/pedal.h`, `include/tuner.h`,
`include/midi.h`, and the corresponding C implementations. The diagram models
structures as UML classes and lists their associated C functions as operations.
Embedded arrays use composition and show their populated counts; fixed storage
capacities are listed in the attributes. `Tuner.midi` references the same
`MidiQueue` embedded in `Engine`. `Engine.active` stores pedal indices, not
additional pedal instances. `Engine.previous` owns the temporary crossfade
snapshot. The SVG is embedded directly so the portfolio and MkDocs need no UML
rendering plugin.

The editable PlantUML source is
[riffline-uml.puml](../diagrams/riffline-uml.puml).
