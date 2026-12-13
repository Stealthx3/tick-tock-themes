# 2026-12-13 sound-pipewire: feedback sounds through a native PipeWire stream

## The problem
On the maintainer's workstation (release 1 candidate, Qt 6.10.2), feedback sounds sputtered once a Discord call started. During a screen share they could no longer be heard at all.

`pw-top` showed:
- the graph at quantum 256;
- plasmashell's QSoundEffect stream underrunning on every cycle (ERR 1445, then 15348);
- during the screen share, Discord's capture linked directly to that stream.

Ubuntu's Qt plays only through pipewire-pulse: its PipeWire audio backend is not built in.

## The fix
- **`src/renderer/soundbackend.h`** (Qt Core only, renderer layer): an interface FeedbackSounds plays through when a sound backend plugin is installed.
  - The plugin is found once per process: `TICKTOCK_SOUND_PLUGIN`, else `ticktock/ticktock_sound_pipewire` in Qt's plugin paths.
  - Without a backend (or with `TICKTOCK_SOUND_BACKEND=qt`), QSoundEffect plays as before.
- **`src/host/sound-pipewire/`** (host layer, built when libpipewire-0.3 is found): the plugin.
  - One stream per process, named "Tick-Tock sounds" (node and application name), with media.role Event.
  - Sounds are decoded once to 48 kHz float stereo, and up to 16 are mixed on PipeWire's real-time thread. A lock-free queue carries play commands from the GUI thread.
  - The stream asks for no latency of its own, so it follows the session's quantum (the maintainer's decision of 2026-11-30 stands).
  - The stream is inactive between sounds: it is not scheduled, so it cannot underrun, and a capture of it hears nothing between sounds.
- The renderer stays on Qt and KDE Frameworks. CI's Plasma-free leg builds without the plugin.

## Measured on the Dell
Setup:
- A private PipeWire 1.6.8 with a null sink and WirePlumber's device monitors off. The maintainer's session and the sound card were untouched.
- Qt 6.11.2, 40 trials per row, with `tools/sound-latency` (event to the sound leaving the graph).
- Underruns: the player and three busy loops pinned to one CPU, with `pw-top` sampled for 13 s. "Captured" means a `pw-record` at 1440 frames linked to the player's stream, as Discord's screen share is.

| Quantum | QSoundEffect median / max | Backend median / max | `play()` on the GUI thread |
|---|---|---|---|
| 1024 | 11.4 / 21.5 ms | 10.9 / 21.3 ms | ≤ 0.1 ms |
| 256 | 3.8 / 6.0 ms | 3.4 / 6.0 ms | ≤ 0.1 ms |
| 128 | 2.3 / 3.3 ms | 1.8 / 3.3 ms | ≤ 0.1 ms |

| Underruns (max ERR) | QSoundEffect | Backend | Backend, captured |
|---|---|---|---|
| quantum 256 | 0 | 0 | 0 |
| quantum 128 | 2 (10 in earlier runs) | 0 | 0 |

`pw-dump` showed the node as `"node.name": "Tick-Tock sounds"`, `"application.name": "Tick-Tock sounds"`, `"media.role": "Event"`.

The workstation's case at quantum 256 did not reproduce in the private graph: there QSoundEffect stayed clean at 256 too. It is likely specific to the real device and that machine's load.

## Tried and dropped
One Qt stream per sound, opened on play and closed when done:
- it started 14 ms later than QSoundEffect (median 18 ms at quantum 256);
- it held the GUI thread about 3 ms per play, up to 12 ms;
- it underran more at 128 (ERR 18).

A QAudioSink callback stream with a 4096-frame buffer still underran at 128 (ERR 16).

## Tests
- `renderer.feedback_backend`: with a fake plugin, the theme's sounds are loaded into the backend and played at the volume `played()` reports. A muted player is not played.
- `host.sound_pipewire`:
  - every WAV format (8, 16, 24 and 32-bit, float, extensible, mono, six channels, 44.1 kHz resampled) and Ember's own files decode;
  - refusals give their reasons;
  - with a server, the stream is active only while sounds play. This part skips without a server (CI); it passed against the private PipeWire.
- `renderer.feedback_sounds` is pinned to the QSoundEffect path.

## Next / open points
- **Hand check on the workstation:** join a Discord call, start a screen share, play pies, and check `pw-top` ERR for "Tick-Tock sounds". It should stay at 0, with the sounds heard throughout.
- **Packaging (tick-tock-shell):** the .deb installs `ticktock_sound_pipewire.so` under Qt's plugin directory, `ticktock/`, and depends on libpipewire-0.3-0 (already present with Plasma).
- **Interface needs:** none. Every component using FeedbackSounds (home, Timepiece, notifications, controls) gets the backend with no change.
