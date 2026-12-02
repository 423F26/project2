# Release roadmap

**Final software baseline reviewed: 2026-12-02.** Riffline's release scope is a Raspberry Pi guitar
pedal board with deterministic C DSP, seven built-in effects, LV2 plugins,
a tuner with internal MIDI events, native touchscreen and CLI controls, session
restore, and physical controls. ML training and inference have been removed.

The [project and sprint backlogs](../agile/README.md) hold the acceptance
criteria, evidence, and final dispositions. The original course dates
remain checkpoints; a planned date does not establish acceptance.

## Working baseline

The current engine supports an ordered, adjustable effect chain with bypass
and crossfades. The built-in effects are Overdrive, Fuzz, Delay, Tremolo,
Chorus, Limiter, and Noise Gate. LV2 loading supplies additional effects, including Octave.
The deterministic tuner analyzes dry input and emits note events into a
bounded MIDI queue. The native UI, CLI, encoder, and footswitch use
the local command interface. The desktop launcher saves and restores the last
session. Named preset banks are not part of that session-restore feature.

The [Pi setup record](../../HW/piADAC/RASPBERRY_PI_SETUP.md) documents ADAC
streaming, desktop autostart, and mixer checks performed on November 11.
These establish a deployed baseline, with further endurance and analogue
acceptance work still needed.

## Final hardware and player acceptance

- Record sustained Pi audio, audible switching, GPIO/encoder operation,
  combined-control endurance, and output-level checks.
- Measure analogue round-trip latency against the existing 30 ms release
  target. Keep the January 15, 2027 target for 10 ms optimization separate.
  Octave reports 16 ms of algorithmic delay, which must be included when
  defining test chains.
- Rehearse the documented update and rollback procedure on the assembled Pi.
  Session restore, validation, rollback and restart behavior pass software tests.
- Address the [November 13 user feedback](../user_tests/user-testing-report.md):
  input noise, accessibility and per-pedal state recognition. Noise Gate is delivered for idle
  gaps; verify the final noise result with a player.
- Complete the focused client session and record observed tasks, confusion,
  and follow-up results before final acceptance.
- Record final assembly and power/shutdown validation. User and recovery guides
  are delivered. Enclosure, waveform and harder-overdrive preference work are
  deferred from the final software baseline, along with sub-10 ms optimization.

The Pi product uses one build and `run-pedal.sh` for startup. Settings now save
under `~/.config/riffline`, with logs under `~/.local/state/riffline`. Older
`ml-guitar-pedal` files remain readable for migration. The browser and HTTP
server were removed on December 2, 2026.
