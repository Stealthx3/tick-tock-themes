# 2026-12-17: the sound decisions of 2026-12-17 (round 32)

The maintainer chose on the sounds thread's listening page (tick-tock-shell `tools/sound`, audit of 2026-12-16).

## Done
- **A fast spin is a little quieter.** `FeedbackSounds::tick()`: a tick that comes less than `QuietFromMs` (150 ms) after the last one is `QuietPerHalvingDb` (1.5 dB) quieter each time that pause halves, about 3.6 dB at the fastest (28 ms). Slow ticks are unchanged. The A to Z reel at full speed: -26.1 LUFS instead of -23.2 on the listening page (its middle choice), under the select chime (-24) again. It applies to every `tick`: aim crossings, reels, dials, the color wheel and the hub pad.
- **Silent over a fullscreen app (rule 1.18).** `SoundGate.fullscreen` follows the Timepiece: its `Presence` on `org.ticktock.Timepiece` `/Timepiece`, read when it appears, followed by PropertiesChanged, false when it leaves. "behind" means a fullscreen app (or a borderless one covering the screen) on top of every other window on the Timepiece's screen (rule 4.20), the same rule the Timepiece hides by. No change in tick-tock-timepiece was needed.
- **Incoming calls still sound there.** `FeedbackSounds.overFullscreen`: such a player sounds behind a fullscreen app; Do not disturb and ducking still apply. tick-tock-notifications sets it for a call's arrival.

## Tests
`feedback_sounds`: `theGateSilences` (a call over fullscreen, not in Do not disturb), `theGateFollowsTheTimepiece` (a fake Timepiece on the session bus), `fastTicksAreQuieter`. `second_theme`'s tick test waits 170 ms instead of 60 so its tick is a slow one.

## Open
- The Timepiece sits on one screen. A fullscreen app on another screen does not silence the shell, and one on the Timepiece's screen also silences a pie opened on another screen. Per-screen would need each player to know its screen; not asked for.
- KDE Connect calls (round 33) are tick-tock-notifications' to recognise as calls.
