# 2026-12-16 sound-steady-stream: the sounds come back after the sound server restarts

Found with the sound harness (tick-tock-shell, `tools/sound`). All of it is in
the PipeWire backend (`src/host/sound-pipewire`); no sound is new or different.

**1. Silent until the next login after the sound server restarts.** The backend
never noticed that the server was gone: no stream, no sound, no warning. It now
hears that the connection broke, and the next sound connects again (at most one
try a second while there is no server; nothing polls).

| The real home pie, server restarted after it had started | before | after |
| --- | --- | --- |
| sounds heard of those asked for | 0 of 66 | 65 of 65 |
| the first one after it, on the GUI thread | - | 1.4 ms, once (4 ms in the Ubuntu 26.04 image) |

**2. At a long cycle two ticks played as one, twice as loud.** Sounds asked for
within one cycle all began at its start. They now keep their distance, and one
sound never starts closer than 15 ms to itself.

| Fast sweeps and a fast reel, 2048 frames a cycle | before | after |
| --- | --- | --- |
| ticks that fell on another | 22 of 100 | 0 of 189 (two runs) |
| true peak | -4.1 dBTP | -10.2 dBTP, as a tick alone |

**3. The stream stays on for a second after the last sound.** It was turned on
again for nearly every tick of a slowing reel. That lost nothing (1376 of 1376 ticks
heard), but made some late.

| About 1380 sounds, ticks 45 to 125 ms apart, 256 frames a cycle, every processor busy | before | after |
| --- | --- | --- |
| the stream turned on | 1279 times | 4 times |
| asked for to first sample, median / most | 3.5 / 21.3 ms | 2.6 / 5.3 ms |
| on the GUI thread, median / most | 0.017 / 2.8 ms | 0.003 / 0.1 ms |

At rest it is off as before: 0 wakeups.

After a wait longer than a cycle (an output that has to wake up), only the
newest of several equal sounds is played, not all at once.

With a call and a screen share at 256 frames, two runs: 291 of 291 sounds whole, no
underrun, as before the change.

**What the extra second does to others** (two runs each, Ubuntu 26.04 image):
beside a player that asks for 2048 frames the graph stays at 2048. The stream is
off about 1.3 s after a sound. The output suspended in that second: the next sound
is whole. The output removed in it: the sounds go on, whole, on the other one.

**Measured on** the Dell (Qt 6.11.2, PipeWire 1.6.8, real-time priority for the
sound threads). Null sinks: what a real card adds is not in these numbers.

**Tests:** `host.sound_mixer`, new, needs no sound server: the mixing now is a
class of its own (`soundmixer.h`).

**Open:** a program that starts while there is no PipeWire at all still plays
through Qt Multimedia until it ends, as before.
