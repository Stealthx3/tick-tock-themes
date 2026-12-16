# 2026-12-15 sound-loading: loading feedback sounds no longer hangs on Qt 6.8

**Found by:** pins round 30 in tick-tock-shell (Debian 13). A timepiece test
hung for 300 s inside `FeedbackSounds::setTheme`.

**Cause:** a deadlock in Qt 6.8's sample cache, which QSoundEffect uses. Asking
for a file that is still being decoded takes the cache's lock, then the
sample's; Qt's loading thread takes them the other way round. FeedbackSounds
asked twice in a row for every file (two voices). Qt 6.9.3 has the same code.
Qt 6.10.2 loads in another way, without it. The PipeWire backend never goes
there.

**Done:** `SampleLoader` (`src/renderer/sampleloader.h`), one for the process,
loads each file once at a time. Every FeedbackSounds makes its voices when the
file is decoded, and never asks for one that is not. A sound played before that
still sounds, as soon as it can. The PipeWire path is unchanged.

**Checked** in the Debian 13 image, Qt 6.8.2. The loop makes two players a round
up to 2 ms apart, and now and then changes a theme in the middle of loading:

| | before | now |
| --- | --- | --- |
| no audio output, 3000 rounds | hung 6 of 6 | survived 6 of 6 |
| PulseAudio with a null sink, 1500 rounds | hung 2 of 2 | survived 4 of 4 |
| the new test `loadingNeverHangs` | hung 3 of 3 | passes |

Leaving the application while sounds load ended cleanly in 240 runs of 240
(`leavingWhileLoadingEnds`: a first version of the loader hung there). The two
feedback tests also pass on Qt 6.10.2 and 6.12.1.

**Open points**, both there before:

- On Qt 6.8 a WAV that is cut short never finishes loading, and Qt then waits
  for it for ever when the application ends. Before this change it also hung at
  a theme change. The shipped sounds are whole, so only a damaged theme pack
  would do it. `Theme` could refuse such a file where it already checks WAVs.
- `feedback_sounds_test`'s `theGateSilences` fails on Debian where there is an
  audio output: the gate's D-Bus lookup resets the Do not disturb the test set.
  CI has no output, so it does not show there.
