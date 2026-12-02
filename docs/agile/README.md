# Final product record

**Product review: December 2, 2026.** Riffline's final software product is a native Raspberry Pi guitar pedal: one build and launcher, seven built-in effects plus bundled Octave, a numeric flat/sharp tuner, saved sessions, ADAC mixer controls, and local CLI/GPIO control. The HTTP server and browser interface have been removed.

The [project backlog](project-backlog.xlsx), [final delivery record](sprint-backlog.xlsx), and [burndown](burndown.xlsx) now describe delivered behavior and the final acceptance position. The sprint workbook retains the original course milestones as a separate historical schedule. Those dates do not establish product acceptance.

| Final disposition | Items | Meaning |
| --- | ---: | --- |
| Done | 14 | Delivered and supported by software checks or the recorded Pi baseline. |
| Verification pending | 19 | Hardware, assembly, analogue performance, accessibility, or player acceptance lacks a final record. These checks remain visible alongside the delivered software. |
| Deferred | 4 | P18 enclosure, P24 sub-10 ms optimization, P36 harder-overdrive comparison, and P39 waveform are outside this final software baseline. |
| Removed | 4 | P06, P07, P08, and P25 retain the retired ML requirements for traceability. |

The 30 original outcomes plus 11 additions give **41 recorded outcomes**. Removing four ML outcomes and deferring four items leaves **33 release outcomes: 14 delivered and 19 awaiting verification**. Scope reduction is kept separate from completion. P41 records the new Noise Gate; the tuner display correction is part of P31.

All **11 CTest suites pass** for the reviewed software, including native eight-pedal controls, exact numeric tuner labels, gate DSP at multiple rates, session recovery, and launcher supervision. The strict documentation build passes. See [scope and acceptance](scope-review.md), [build and tests](../dev/development.md), and the [release audit and recovery guide](../dev/release.md).

The final software record does not assert unperformed device tests. Remaining acceptance covers a sustained assembled-Pi run, audible switching, touch and physical controls, power behavior, controlled audio measurements, the 30 ms analogue round-trip target, hardware-library/export consistency, and focused player/accessibility checks. The November 11 Pi deployment and November 13 player feedback remain source evidence; neither is relabeled as a December 2 hardware test.

Aiden Bellcock is the hardware lead and Blake Sigmundstad the software lead, following the recorded team roles. Cross-system and player checks are assigned to the team. Completion dates are present only for delivered outcomes with evidence; December 2 in the review column is a review date.
