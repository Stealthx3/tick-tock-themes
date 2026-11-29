# Status

## Check first: feedback-sound latency (measured 2026-11-29)

**Result: Qt Multimedia's `QSoundEffect` is fast enough, and as fast as driving PipeWire directly, when Qt plays through PipeWire (Qt 6.10 and later; Qt 6.12 in the lab).** In both cases, the delay from an event to its sound leaving the PipeWire graph is decided by the graph's quantum, not by the API: on average about half a quantum, and never more than one. Qt over PulseAudio (`pipewire-pulse`) adds about one more quantum. The theme renderer therefore plays feedback with `QSoundEffect` (renderer layer, Qt only, no new dependency) and does not need its own PipeWire client.

Measured in the lab guest, with no audio device: a headless PipeWire 1.6.12 with a null sink at 48 kHz, in an Arch image with Qt 6.12.1 (`tools/sound-latency`, run by `scripts/lab.sh run 'tools/sound-latency/run-in-lab.sh 40'`). A PipeWire capture stream on the sink's monitor timestamps the first sample of a 10 ms click; the "event" is the moment just before `play()`. 40 trials each, in milliseconds:

| Graph quantum (frames at 48 kHz) | Direct PipeWire stream | `QSoundEffect`, PipeWire backend | `QSoundEffect`, PulseAudio backend |
|---|---|---|---|
| 1024 (21.3 ms, the VM's default) | median 10.1, p95 19.8, max 20.9 | median 10.7, p95 20.1, max 20.8 (2 of 40 plays never sounded) | median 23.2, p95 31.2, max 32.1 |
| 256 (5.3 ms) | median 2.4, p95 4.5, max 5.3 | median 2.5, p95 5.0, max 5.0 | median 3.6, p95 5.7, max 8.1 |
| 64 (1.3 ms) | median 0.7, p95 1.3, max 2.7 | median 0.9, p95 1.0, max 1.9 | median 0.9, p95 0.9, max 1.7 |

Accuracy is about ±1 ms (the capture side's own timing). Findings to carry forward:

- **The quantum matters most.** At PipeWire's usual default of 1024 frames, feedback is up to 21 ms late in the graph alone, before the device adds its own buffer. A quantum of 256 keeps it under about 5 ms. Whether the shell should ask for a small quantum for its feedback stream (for example `PIPEWIRE_LATENCY=256/48000`, or a node property), at what cost in power, is an open point below.
- **Dropped plays:** at quantum 1024, `QSoundEffect` on the PipeWire backend twice in 40 plays produced no sound at all within 250 ms. Not seen at 256 or 64. To recheck on real hardware; if it holds, a fallback to a direct stream is cheap (the tool already has one).
- **Not measured:** the device's own output latency (ALSA period and the DAC), which only real hardware shows; Ubuntu 26.04's Qt (Plasma 6.6 LTS image), whose Qt Multimedia version decides whether it has the PipeWire backend; and the delay from an input event through QML to `play()`. The real-hardware check is on tick-tock-shell's Linux machine checklist (see Interface needs).

## Milestone M6 (themes): in progress

Branch `m6-theme-format`.

## Next

- The theme format, version 1, documented in `docs/theme-format.md`.
- The default look (Ember) through the engine's geometry and look split.
- A second theme, and the second-theme test.

## Open points

- See the release 1 plan, section 10, for design points this component touches.
- **Feedback quantum:** whether the shell asks PipeWire for a small quantum (about 256 frames) for feedback sounds, which keeps them under about 5 ms in the graph, or lives with the session's default (often 1024, up to 21 ms). A technical choice with a power cost; no design document sets a latency target.
- Placeholder names chosen at M0 by the integration session, not by a design document: CMake package `TickTockThemes`, targets `TickTock::ThemesCore`, QML URI `org.ticktock.themes`. To confirm or rename before other projects depend on them.
- Toolchain minimums (CMake 3.24, Qt 6.8, KDE Frameworks 6.13) are the lowest that Debian 13 brings; whether release 1 needs lower or higher ones follows from the 6.6 LTS question (plan section 10).

## Interface needs

- **tick-tock-shell, Linux machine checklist:** on real hardware with a sound card, measure the feedback delay end to end (input event to sound at the speaker, for example with a microphone at the speaker and the click of a key), at the session's default quantum and at 256; and check whether `QSoundEffect` drops plays at quantum 1024 as it did twice in the lab.
