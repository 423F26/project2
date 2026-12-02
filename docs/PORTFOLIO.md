# Montana State University Computer Science Department
# Senior Team Portfolio — Riffline

**Course:** ESOF 423  
**Semester:** Fall 2026  
**Team members:** Aiden Bellcock, Blake Sigmundstad  
**Status:** Final software product

**Scope reviewed:** December 2, 2026. The current product uses deterministic
audio processing. Machine learning, model training, and gesture assistance have
been removed from the release scope.

## 1. Program

Riffline is a Raspberry Pi guitar pedal board. Its C engine processes 
live audio through an adjustable effect chain, supports LV2 plugins, and
provides a deterministic tuner and a native touchscreen interface. The seven
built-in effects are Overdrive, Fuzz, Delay, Tremolo, Chorus, Limiter, and Noise Gate;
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

Aiden led hardware development and contributed to software. Blake led software development. The shared interface is documented through the GPIO mapping, audio configuration and native application controls.

| Member | Primary contribution |
| --- | --- |
| Aiden Bellcock | Hardware development and supporting software work. |
| Blake Sigmundstad | Audio engine, native UI, controls, startup and software verification. |

## 3. Design pattern

The **Adapter** pattern appears in [`src/footswitch.c`](https://github.com/423F26/project2/blob/main/src/footswitch.c). It reads GPIO edge events from `gpiomon` and translates each press into an engine command:

<mark><code>char *reply = pedal_send("toggle");</code></mark>

This lets physical input reuse the same Unix socket protocol as the CLI and encoder, keeping GPIO monitoring outside the audio engine.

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
reviewed on **December 2, 2026**. Operations listed in each box are C functions
that take the corresponding structure as an argument. Filled diamonds show
owned, embedded storage; the open arrow shows the tuner's reference to the
engine-owned MIDI queue. Multiplicities show populated entries within fixed
capacity arrays.

![UML class diagram of Engine, Pedal, ControlPort, Tuner, MidiQueue, and MidiEvent](diagrams/riffline-uml.svg)

The engine owns the pedal library, an ordered board of indices, a previous-board
snapshot for crossfades, the deterministic tuner, and its MIDI queue. A pedal
holds built-in effect state or an LV2 instance and its control ports. The tuner
analyzes dry input before the effect chain and writes note events to the shared
queue. CLI, native UI, and physical controls use the engine's local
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
December 2 closeout records the final native product, seven built-in effects,
corrected tuner display, release audit and 11 passing software suites. Removed
ML work and deferred enhancements remain distinguishable from delivered work.
Separate software and hardware acceptance checks make unfinished validation
visible.

---
