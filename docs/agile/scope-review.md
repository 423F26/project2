# Scope and acceptance review — November 16, 2026

Riffline's release is a Raspberry Pi guitar pedal board using deterministic C
audio processing and pitch detection. Machine learning has been removed from
the release scope. The project backlog is the acceptance register; the sprint
backlog mirrors its outcomes, criteria, status, and evidence and assigns
proposed completion phases.

## Scope changes

| IDs | Decision | Traceability |
| --- | --- | --- |
| P06, P07, P08 | Remove ML dataset collection, pitch training, and pitch inference. | Retain original outcomes with **Removed** status. P31 covers the implemented deterministic tuner. |
| P25 | Remove learned gesture-aware effect assistance. | Retain the original outcome as **Removed**; manual controls remain the release behavior. |
| P10 | Track last-session save/restore. | Replace the former named-preset criterion with board, values, bypass, and encoder restoration. Named preset banks are outside this item. |
| P26 | Track serial multi-effect boards independently. | Remove the dependency on ML assistance and preset banks. Accept chain operations against current software tests. |
| P27 | Track software and plugin updates. | Remove model deployment from update/rollback acceptance. |
| P31–P34 | Add explicit current feature outcomes. | Deterministic tuner, internal MIDI transport, LV2 loading/Octave, and the assignable physical encoder. |
| P35–P40 | Add user-test follow-up outcomes. | Noise, overdrive character, pedal-state visibility, color accessibility, waveform display, and the incomplete focused client test. |

P35–P39 follow the independent feedback in the
[November 13 user testing report](../user_tests/user-testing-report.md). P40
records the report's missing client session. The waveform display is a proposed
final enhancement; the other feedback and client tasks contribute to release
acceptance. No reported concern is marked fixed without follow-up evidence.

## Current acceptance snapshot

The original baseline had 30 outcomes. Ten additions and four removals yield
**36 active outcomes**. Seven are accepted, 19 are in progress, and ten are
planned, leaving **29 open**. The four removed outcomes count as scope reduction,
not completed work.

| Accepted IDs | Acceptance evidence |
| --- | --- |
| P01, P02 | The [Pi setup record](../../HW/piADAC/RASPBERRY_PI_SETUP.md), dated November 11, records the Pi/OS/kernel, reboot checks, and ADAC capture/playback at 44.1/48 kHz. P02 accepts digital streaming; analogue quality remains open. |
| P09 | The November 16 clean Release build passes built-in effect, limiter, and command/HTTP tests. Six built-in effects are selectable and adjustable. |
| P26 | Core and protocol tests pass ordered-board, configuration, and bypass checks. Browser and native controls expose the serial board. |
| P31 | Tuner tests pass generated-note checks at 44.1, 48, and 96 kHz, including tracking, silence, and disabling. |
| P32 | Tuner and protocol tests pass note-event queue and transport checks, including ordering, overflow, and partial draining. External MIDI hardware output is outside this acceptance. |
| P33 | Core/protocol tests pass the local LV2 gain fixture. Octave tests pass pitch direction, mix, bypass, and input validation. |

All seven CTest suites passed for the reviewed source: `pedal-audio-settings`,
`pedal-core`, `pedal-limiter`, `pedal-encoder`, `pedal-tuner`, `pedal-octave`, and
`pedal-protocol`. The protocol suite needs Unix-socket and loopback HTTP
permission and passed when run with that permission. These results establish
software behavior; they do not establish analogue performance or physical GPIO
operation. See [build and tests](../dev/development.md).

Session restore, desktop autostart, the native UI, mixer controls, and the
encoder have implementation or deployment evidence. Their remaining acceptance
checks are visible in P10, P14–P17, P20, P22, and P34. Noise measurements and user
feedback now contribute evidence to P21, P23, and P35, without claiming final
audio or usability acceptance.

## Proposed remaining work

| Phase | Course checkpoint | Open items | Intended work |
| --- | --- | ---: | --- |
| S6 | November 20: Post Mortem | 5 | Session restore, screen validation, interface clarity, pedal-state visibility, and color accessibility. |
| S7 | December 4: Production Readiness | 21 | Remaining hardware/integration, audio quality, overdrive review, client testing, software recovery, assembly, and the 30 ms release gate. |
| S8 | December 11: Presentations | 1 | Proposed waveform display. |
| S9 | December 17: Demo Video, Portfolio | 1 | Final user/service documentation and portfolio materials. |
| S10 | January 15, 2027: Post-course optimization | 1 | The separate 10 ms optimization goal. |

These phases are proposals as of this review, with owners still unassigned.
The Production Readiness phase holds most remaining work; its date is not a
claim of feasibility or completion. Hardware dependencies and client
availability need to be checked when the team commits to work.

## Burndown accounting

The burndown retains the original 30-item plan and course dates for comparison.
Original-scope remaining counts are 30 on October 16, 30 on October 23, 28 on
October 30, 28 on November 6, and 26 on November 13. These counts cover P01–P30.
The current scope adds ten outcomes and removes four ML outcomes. Three of the
added outcomes are complete, leaving 29 open on November 16.

The separate current-scope table starts on November 16 at 29 open. Its proposed
closures are 5, 21, 1, 1, and 1 across S6–S10. Both backlogs list start,
target-finish, and completion dates. Future actual balances stay blank until
work is completed. Counts are unweighted outcomes, not story points or hours.
Review-to-review changes should distinguish accepted work, new outcomes, and
removals.

Keep project and sprint statuses and evidence synchronized. Update the current
accepted count in the burndown after acceptance, and record the review date.
Record a new scope review when outcomes are added, removed, or materially
changed. Keep historical phase balances tied to the original-scope completion dates.
