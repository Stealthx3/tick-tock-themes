# The sound stream rests again after a loop called off at once (2026-12-31, branch `fix/sound-stream-rests`)

On a handheld, "Tick-Tock sounds" of plasmashell was still `running` after 12 minutes, while those of four other Tick-Tock processes were idle. A running stream keeps the speaker's amplifier awake.

**A lost pause, found and fixed.** The real-time side asks for the pause once and remembered that it had asked until it next mixed a sound. A loop (the Table's ambiance, the slide of a pulled slice) turns the stream on without giving the mixer a sound. Raised above 0 and back to 0 between two cycles, it left the stream on with nothing to mix and the pause counted as already asked for: it ran, silent, until the next feedback sound. The first time after a connect was fine, each later one was not. Now the loop thread clears that mark whenever it answers, so the next quiet cycle can ask again.

**Not every running stream is this.** Ember's ambiance is on by default, and while it is heard (-42 LUFS, easy to miss) the stream runs by design (`2026-12-16-sound-loops.md`). Only plasmashell plays it, from the start of the session, so it fits what was seen on the handheld at least as well. To tell them apart there: set Ambiance volume to 0; the stream should be idle two seconds later. Whether the ambiance should rest on battery is the maintainer's decision; nothing here changes it.

Tried without a fault, against a private PipeWire 1.6.12: a stream that connects and never plays (suspended), a sound asked for before there is an output, an ambiance faded in and out, and sounds timed around the pause.

**Tests**: `host.sound_pipewire` `aLoopCalledOffAtOnceLetsTheStreamRest` (fails before, 20 of 20 after). The test now starts its own PipeWire, WirePlumber (no hardware) and null sink in a private folder, so it no longer plays into the computer's own server; it skips where they are not installed. This repository's CI does not build the sound plugin, so the test does not run there.
