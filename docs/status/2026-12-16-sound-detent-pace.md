# 2026-12-16 sound-detent-pace: every step of a dial sounds

**Found by** the sound harness (tick-tock-shell, `tools/sound`): eleven quick
notches of the wheel over the Timepiece's volume gave 4 ticks, 150 ms apart.

**Cause:** `detent` fell under `EventGapMs` (150 ms), the limit that makes a burst
of notifications sound once. Where a control asks for `detent` and is refused
(tick-tock-controls, the detent dial), it plays the ratchet `tick` instead, so a
dial turned quickly mixed two sounds.

**Done:** `detent` keeps the tick's pace, at most one per 28 ms
(`TickIntervalMs`). Every other event keeps the 150 ms. The sound, its file and
its volume are unchanged.

| Real Timepiece, notches 50 ms apart | before (Dell) | after (Ubuntu 26.04 image) |
| --- | --- | --- |
| notches that sounded | 4 of 11 | 12 of 12 |
| ticks a second | 7 | 20 |

**Tests:** `renderer.feedback_sounds` `aDialsStepsAllSound` (fails without the
change).

**Open:** the Timepiece turns its volume with `detent`, the dials in a pie with
`tick`: two sounds for the same thing. Which one it should be is the
maintainer's to say.
