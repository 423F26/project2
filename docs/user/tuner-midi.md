# Tuner and MIDI events

The tuner listens to the mono guitar input before Overdrive, Fuzz, or other effects. Tap **TUNER** in the native UI, play one note, and read the nearest note name, detected frequency, and cents flat or sharp. The display shows values such as `440.0 Hz`, `12.3 cents FLAT`, and `17.4 cents SHARP`. Flat means tune up; sharp means tune down. The center of the meter is in tune within 5 cents. Tuning uses A4 = 440 Hz and detects roughly 65–1200 Hz. It needs about 100 ms of stable signal before a new reading appears; noisy or polyphonic input may not yield a reliable note.

Tracking is on by default. Use the native tuner panel's **TRACKING** button, `pedalctl tuner off`, or `pedal-engine --no-tuner` to disable it. Disabling tracking sends a note-off for any active internal MIDI note.

The tuner generates MIDI note on/off events internally after the pitch stabilizes. Read and consume them with `pedalctl midi-events`. Each event has a frame timestamp and `status`, `data1`, and `data2` MIDI bytes. A note-on uses status `144` (channel 1), the detected MIDI note number, and a velocity derived from signal level; note-off uses status `128` and velocity zero. Reading events drains the queue, so use one consumer. The queue holds 256 events and reports any dropped events.

This is an internal event API; it does not yet send MIDI to an ALSA sequencer port or a physical MIDI device.
