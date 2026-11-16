# Agile progress

The [project backlog](project-backlog.xlsx), [sprint backlog](sprint-backlog.xlsx),
and [burndown](burndown.xlsx) were reviewed on **2026-11-16** against the current
C runtime, the November 11 Pi deployment record, and the November 13 user
testing report. The release now focuses on deterministic DSP and pitch
detection, LV2 effects, native/browser controls, session restore, and physical
controls. ML training, inference, and gesture assistance have been removed.

| Acceptance status | Items | Meaning |
| --- | ---: | --- |
| Done | 7 | P01, P02, P09, P26, P31, P32, P33 have recorded platform, digital-streaming, or software acceptance evidence. |
| In progress | 19 | Implementation, deployment checks, or feedback exist; remaining acceptance checks are recorded. |
| Planned | 10 | Acceptance work is still to be completed. |
| Removed | 4 | P06, P07, P08, P25 retain the original ML outcomes for traceability and are excluded from active scope. |

The original 30 outcomes plus ten additions minus four removals give **36 active
outcomes**, with **29 open as of 2026-11-16**. The added outcomes cover the tuner,
internal MIDI, LV2/Octave, encoder, and user-test follow-up. See the
[scope and acceptance review](scope-review.md) for the decisions, evidence, and
proposed phase counts. Removed work is separate from accepted work.

Both backlogs include start, target-finish, and completion dates. The burndown
shows original-scope progress through November 13 and a current-scope plan
starting November 16. Remaining work runs through S6–S10; future actuals stay
blank until that work is completed.

Key next checks are sustained Pi audio with recovery counts, audible bypass and
output levels, GPIO/encoder operation, combined-control endurance, restart
restore, and measured analogue round-trip latency. The 30 ms release target and
January 15, 2027 target for the 10 ms goal remain distinct. ADAC digital
streaming and desktop startup have recorded checks; final analogue and
electrical validation remain open.
User-test follow-up covers noise, harder overdrive, pedal-state visibility,
color accessibility, the requested waveform, and the incomplete client session.

Update an item to **Done** only when its acceptance evidence is recorded. Keep
the same status and evidence in both backlogs. Update the burndown's accepted
count and dated review after acceptance; record scope changes separately.
Owners remain blank until assigned. The [release roadmap](../dev/roadmap.md)
summarizes the current product direction.
