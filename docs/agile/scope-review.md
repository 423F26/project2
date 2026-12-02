# Final product scope and acceptance

**Reviewed December 2, 2026.** Riffline is a native Raspberry Pi guitar pedal with deterministic C DSP and pitch tracking. This record closes the software development baseline and identifies the evidence still needed for assembled-hardware acceptance.

## Delivered product

The final application has one CMake build and one launcher, `run-pedal.sh`. It provides Overdrive, Fuzz, Delay, Tremolo, Chorus, Limiter, Noise Gate, and a bundled Octave LV2 plugin. The native 800×480 board fits all eight pedals and supports ordering, settings, per-pedal bypass, global bypass and mix. The tuner shows numeric frequency and cents **FLAT** or **SHARP**, with an in-tune range of ±5 cents. Settings restore across launches, invalid sessions are rejected or rolled back, and the launcher supervises the processes it starts.

The product also includes ADAC mixer controls, an assignable encoder, a global footswitch adapter, and direct Unix-socket CLI control. Compatible additional LV2 effects use the CLI. Internal MIDI note events are available through a bounded queue; external MIDI hardware output is outside this baseline.

## Final scope decisions

| IDs / area | Final disposition |
| --- | --- |
| P06, P07, P08, P25 | ML datasets, training, inference and learned assistance remain **Removed**. They are not completed outcomes. |
| P10 | Last-session restoration is delivered; named preset banks are outside the item. |
| P04, P16, P20 | Software bypass, native control and launch supervision are accepted against automated tests. Audible switching, touch and new Pi boot acceptance remain in P29 and the related hardware checks. |
| P27, P30 | Current release packaging, update/recovery instructions and final-product documentation are delivered. An on-Pi recovery rehearsal remains P29. |
| P18, P24, P36, P39 | Enclosure work, sub-10 ms optimization, harder-overdrive preference review and waveform display are **Deferred** from this final software baseline. |
| P31 | Deterministic tuning now includes tested numeric Hz and cents FLAT/SHARP display. |
| P35 | Noise Gate addresses idle gaps, but controlled before/after hum measurements and player acceptance remain unverified. |
| P41 | Noise Gate is a new delivered outcome, with threshold, attack, hold, release, hysteresis and dry-input tuner compatibility. |
| Browser / HTTP | Removed from runtime, build targets, installation and control tests. The final UI is native. |

## Acceptance evidence

The delivered IDs are **P01, P02, P04, P09, P10, P16, P20, P26, P27, P30, P31, P32, P33, and P41**. The project and sprint workbooks contain matching outcome, criteria, disposition, evidence, lead and completion date for each record.

| Evidence | What it establishes |
| --- | --- |
| `pedal-core`, `pedal-limiter`, `pedal-noise-gate` | DSP, serial board changes, parameter limits, transitions, bypass, peak control, and gate behavior. Gate tests run at 8, 48 and 192 kHz and verify continued dry-input tuning. |
| `pedal-tuner`, `pedal-octave`, `pedal-encoder` | Pitch/MIDI behavior, bundled LV2 pitch shifting, and simulated encoder input and assignment. |
| `pedal-audio-settings`, `pedal-protocol` | Mixer-setting validation and direct engine command behavior, including gate controls and imported LV2 processing/configuration. |
| `riffline-session`, `riffline-launcher`, `riffline-native` | Session persistence/recovery, duplicate-launch handling, supervision/cleanup, eight-pedal controls, and exact numeric tuner labels. |
| Strict MkDocs build | Current documentation links and site generation. |
| Isolated desktop installer checks | Shortcut creation, older autostart entry migration, and disabling autostart. |
| [Pi setup record](../../HW/piADAC/RASPBERRY_PI_SETUP.md) | The November 11 deployed streaming, desktop startup and mixer baseline. It is historical device evidence. |
| [Player report](../user_tests/user-testing-report.md) | November 13 findings and the missing focused client session. It does not establish final follow-up acceptance. |

All 11 software suites pass. No analogue round-trip, final acoustic, electrical, touch, GPIO, power-loss or focused-client result is inferred from those tests.

## Final counts and burndown

There are **41 recorded outcomes**: 30 original plus 11 additions. Four remain Removed and four are Deferred. The release scope is **33 outcomes**, comprising **14 Done** and **19 Verification pending**. The previous November 16 review had 36 active outcomes, 7 accepted and 29 open. The final record adds Noise Gate, defers four items, and records the newly verified software outcomes.

The burndown retains the original course plan and historical completion dates. Its current review table now compares November 16 with December 2; it no longer presents S6–S10 as unfinished software implementation sprints. Its current chart measures pending hardware/player acceptance. Future course dates remain historical/planned milestones, with no fabricated actuals or completion dates.

## Hardware and player acceptance

Final assembled-product acceptance remains explicit in the 19 pending records: sustained audio and combined-control endurance; audible bypass; 30 ms analogue latency; circuit/protection/assembly checks; screen/touch/power verification; safe levels and controlled noise measurements; final BOM/export portability; and player/accessibility/client follow-up. The release audit also identifies an absent `pcm5122.lib` entry in the piADAC symbol table and external EasyEDA model dependencies.

The delivered software is the final product baseline. Completing the hardware/player acceptance record requires actual device or player results, with dates and observations, rather than changing the documentation status alone.
