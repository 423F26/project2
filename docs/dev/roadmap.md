# Release roadmap

**Reviewed: 2026-11-16.** Riffline's release scope is a Raspberry Pi guitar
pedal board with deterministic C DSP, six built-in effects, LV2 plugins,
a tuner with internal MIDI events, native and browser controls, session
restore, and physical controls. ML training and inference have been removed.

The [project and sprint backlogs](../agile/README.md) hold the acceptance
criteria, evidence, and proposed completion phases. The original course dates
remain checkpoints; a planned date does not establish acceptance.

## Working baseline

The current engine supports an ordered, adjustable effect chain with bypass
and crossfades. The built-in effects are Overdrive, Fuzz, Delay, Tremolo,
Chorus, and Limiter. LV2 loading supplies additional effects, including Octave.
The deterministic tuner analyzes dry input and emits note events into a
bounded MIDI queue. The native UI, browser, CLI, encoder, and footswitch use
the local command interface. The desktop launcher saves and restores the last
session. Named preset banks are not part of that session-restore feature.

The [Pi setup record](../../HW/piADAC/RASPBERRY_PI_SETUP.md) documents ADAC
streaming, desktop autostart, and mixer checks performed on November 11.
These establish a deployed baseline, with further endurance and analogue
acceptance work still needed.

## Next release work

- Record sustained Pi audio, audible switching, GPIO/encoder operation,
  combined-control endurance, and output-level checks.
- Measure analogue round-trip latency against the existing 30 ms release
  target. Keep the January 15, 2027 target for 10 ms optimization separate.
  Octave reports 16 ms of algorithmic delay, which must be included when
  defining test chains.
- Recheck session restore across restarts and document software update and
  rollback procedures.
- Address the [November 13 user feedback](../user_tests/user-testing-report.md):
  input noise, overdrive character, clearer per-pedal state, color
  accessibility, and a requested waveform display. Re-test changes with a player.
- Complete the focused client session and record observed tasks, confusion,
  and follow-up results before final acceptance.
- Finish assembly, enclosure, power/shutdown validation, and release guides.

Legacy cache and configuration paths containing `ml-guitar-pedal` still name
the runtime's existing storage locations. They do not imply an ML feature.
