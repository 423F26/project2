# Montana State University Computer Science Department
# Senior Team Portfolio — Riffline

**Course:** ESOF 423  
**Semester:** Fall 2026  
**Team members:** Aiden Bellcock, Blake Sigmundstad  
**Status:** Draft

**Scope reviewed:** November 16, 2026. The current product uses deterministic
audio processing. Machine learning, model training, and gesture assistance have
been removed from the release scope.

## 1. Program

Riffline is a Raspberry Pi guitar pedal board. Its C engine processes 
live audio through an adjustable effect chain, supports LV2 plugins, and
provides a deterministic tuner and a native touchscreen interface. The six
built-in effects are Overdrive, Fuzz, Delay, Tremolo, Chorus, and Limiter;
the bundled Octave effect uses the LV2 plugin path.

**Working specifications:** capture and play guitar audio; add, reorder, bypass, 
and adjust effects; display tuning information; restore saved settings; and
operate parameters through an assignable physical encoder. The tuner also
produces internal MIDI note events. Analogue latency and combined hardware
acceptance remain open in the 
[current release plan](agile/README.md).
[project overview](../README.md), 
[source code](https://github.com/423F26/project2/tree/main/src), 
[headers](https://github.com/423F26/project2/tree/main/include),
[project backlog](agile/project-backlog.xlsx).

## 2. Teamwork

[Describe how the team divided work, coordinated changes, and handled problems.]

| Member | Primary contributions | Share of total project time |
| --- | --- | --- |
| Aiden Bellcock    | [Primary Hardware Developer, with some software contriubtions] | [50%] |
| Blake Sigmundstad | [Primary Software Developer] | [50%] |

## 3. Design pattern

The **Adapter** pattern appears in [`src/web.c`](https://github.com/423F26/project2/blob/main/src/web.c), 
in `command_for()` and its caller, `handle()`. It translates browser 
HTTP/JSON requests into the engine's Unix socket commands. For example, 
the `/api/config` branch constructs this command:

<mark><code>snprintf(buffer, sizeof(buffer), "config %s %s %.9g", pedal, setting, value);</code></mark>

The caller sends it through `pedal_send()`. This lets browser controls reuse the engine protocol also used by other clients, keeping HTTP handling out of the audio engine. [Confirm this matches the team's reason for the design.]

## 4. Technical writing

The technical documentation covers 
[architecture](dev/architecture.md), 
[building and testing](dev/development.md), and 
[user setup](user/getting-started.md). The 
[user testing report](user_tests/user-testing-report.md) records feedback 
about noise, overdrive, pedal-state visibility, 
and accessibility; the client test remains incomplete.

## 5. UML

The following UML class diagram documents the implemented C data structures as
reviewed on **November 16, 2026**. Operations listed in each box are C functions
that take the corresponding structure as an argument. Filled diamonds show
owned, embedded storage; the open arrow shows the tuner's reference to the
engine-owned MIDI queue. Multiplicities show populated entries within fixed
capacity arrays.

![UML class diagram of Engine, Pedal, ControlPort, Tuner, MidiQueue, and MidiEvent](diagrams/riffline-uml.svg)

The engine owns the pedal library, an ordered board of indices, a previous-board
snapshot for crossfades, the deterministic tuner, and its MIDI queue. A pedal
holds built-in effect state or an LV2 instance and its control ports. The tuner
analyzes dry input before the effect chain and writes note events to the shared
queue. Browser, CLI, native UI, and physical controls use the engine's local
command interface; see [architecture](dev/architecture.md) for the process
boundaries and the diagram's editable source.

## 6. Design trade-offs

In [`src/dsp.c`](https://github.com/423F26/project2/blob/main/src/dsp.c), 
the engine crossfades between old and new effect chains when settings change. 
Processing both chains temporarily costs CPU time and state memory, but 
smooths the transition compared with switching immediately. 
This favors audio continuity; suitability on the Pi still depends on 
measured performance. 

## 7. Software development life cycle model

The repository's [backlogs and burndown](agile/README.md) record an iterative,
agile approach with course checkpoints and explicit acceptance checks. The
November 16 scope review removes the four ML outcomes, records the implemented
C features, and adds follow-up work from the November 13 user testing report.
Separate software and hardware acceptance checks make unfinished validation
visible.

---
