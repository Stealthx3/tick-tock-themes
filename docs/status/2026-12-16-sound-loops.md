# 2026-12-16 sound-loops: the Table's ambiance loops in the shell's own sound stream

**Found by** the sounds audit (2026-12-16, row 8): while the Table's ambiance
plays, Qt's media player decodes the 4 s loop again and again, 189 wakeups and
15 ms of processor a second for as long as the Table is up.

**Done**
- `SoundLoops` (`src/renderer/soundbackend.h`): a second interface of the sound
  backend plugin. Start a loaded sound as a loop, set its volume as often as
  needed, stop it. A backend without it (an older one, a test's, the harness's
  probe before its update) still plays feedback sounds; `soundLoops()` is then
  null.
- The PipeWire backend has it. Up to four loops are mixed in "Tick-Tock
  sounds" beside the feedback sounds (`SoundMixer`):
  - the last frame is followed by the first: no seam;
  - each volume change is reached over one cycle, so a fade set every frame
    never clicks;
  - at volume 0 a loop keeps its place, and the stream rests a second later as
    before (0 wakeups);
  - a mono file is spread over both channels 3 dB down in each, as Qt's media
    player plays it, so the ambiance keeps its level (and its file's -42 LUFS);
  - stopping the feedback sounds (`stopAll`) leaves loops alone;
  - when the sound server restarts while a loop is heard, the backend connects
    again by itself, once a second until the server is back. Before, only the
    next feedback sound did.
- `LoopSound` (QML): `source`, `volume` (an amplitude), `playing`, `available`,
  `errorString`. A plain player: the Table keeps its own fades and volume rules.

**Measured on the Dell** (Qt 6.11.2, PipeWire 1.6.8) with the shell's sound
harness (`tools/sound`, scenario `ambiance`, the Table's player alone, a
private PipeWire with a null sink at 1024 frames, 30 s of
`/proc/<pid>/task/*/schedstat` and voluntary context switches, three runs each
taken in turn):

| While the ambiance plays | Qt's media player | `LoopSound` |
| --- | --- | --- |
| wakeups a second | 184, 190, 189 | 47, 47, 47 |
| processor, ms a second | 17.4, 17.7, 17.8 | 3.7, 3.8, 3.8 |
| level in each channel, of the file's | 0.707 | 0.707 |
| samples in 12 s that are not the loop's | 0 | 0 |

The 47 are PipeWire's data loop, once a cycle. Faded to silence (Do not
disturb, fullscreen, music), Qt's paused media player still took 94 wakeups
and 61 ms a second (two runs); the loop at 0 lets the stream rest: 0 and 0.
With the sound server restarted while it played (`--restart`), the media
player stayed silent; the loop came back with no seam.

**Tests**
- `host.sound_mixer`: no seam at 256, 1000, 1024 and 2048 frames a cycle; a
  gain change moves over one cycle and never jumps; a quiet loop lets the
  stream rest and resumes where it stopped; sounds mix over a loop, `stopAll`
  leaves it, four slots and no fifth.
- `renderer.feedback_backend`: `LoopSound` through the fake backend: loaded
  once, silent until playing, every volume handed on, paused at 0, a new
  source a new loop, a missing file said so, the loop ended with the player.
- `host.sound_pipewire` `aLoopKeepsTheStreamOnWhileItIsHeard`: with a server,
  the stream stays on while the loop is heard and rests once it is at 0. Skips
  without a server (CI); passed on the Dell against a private PipeWire 1.6.8
  (Qt 6.11.2), as did the rest of that test.

**Interface needs:** tick-tock-table plays its ambiance through `LoopSound`
(its PR `ambiance-shell-stream`); tick-tock-shell's sound harness probe forwards
`SoundLoops` (its PR `sound-harness-loops`). Merge this one first.

**Open:** a theme whose ambiance the backend cannot read (not a WAV it
decodes) stays silent instead of falling back to Qt's media player.
