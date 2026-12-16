# 2026-12-15 sound-cut-short: a damaged sound file fails instead of hanging

The two open points of `2026-12-15-sound-loading.md`.

**Done**
- A WAV that holds less than it says counts as failed: its event stays silent and one warning names the file. Qt 6.8 waits for the missing part for ever, which hung quitting (and, before #145, a theme change). `wavProblem()` (`src/renderer/wavcheck.h`) reads the file's chunks before QSoundEffect gets it: cut short, no format, no sound, or ending in the middle of a sample.
- `Theme` lists the same problem in its `warnings`, for theme authors.
- SoundGate: with no notification service to ask, the late "no such service" answer no longer ends a Do not disturb the host had set meanwhile. This is what made `theGateSilences` fail on Debian with an audio output.
- Tests: `aDamagedSoundFails` (seven kinds of damage, each in a process of its own that loads, changes theme and quits; on Qt 6.8.2 six of them hang without the check). `theGateSilences` passes with an audio output.

**Unchanged:** the PipeWire backend reads files itself and plays the part of a cut-short file that is there.

**Next:** nothing open here.
