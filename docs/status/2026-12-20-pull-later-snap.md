<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# 2026-12-20: a pulled slice sounds as it slides (branch feat/pull-later-snap)

The maintainer: "The destruct slice snap needs to happen later and be more abrupt, and a sound needs to apply to the sliding action." This is the sound; tick-tock-controls' branch of the same name moves the snap and plays it.

## Done

- **A new sound event, `pull`**, a loop. Ember's is `glass-rim.wav`: a finger drawn round the rim of a glass, synthesized by `tools/generate-theme-assets.py` (`glass_rim()`), 2 s, -31 LUFS integrated (heard 3 dB lower, as every mono loop). PLACEHOLDER level and voice. Its two notes, at the notch, are the notch click's own body (990 and 1585 Hz), so the rise ends in the click.
- **`FeedbackSounds.slide(amount, category)` and `endSlide()`.** From the start of the pull to the notch the loop rises an octave and by 12 dB, and both come back down with the hand. While the hand rests it falls to a fifth of its level (about 0.2 s); moving again brings it back in two frames. `endSlide()` silences it within the same cycle of the graph; the loop is given back a quarter of a second later.
- **Every rule of `play()` holds all the while**, checked on each frame: Theme sounds off, All sounds, the Controls volume, the notch's own level (`NotchLevel`, no new setting), the host's mute, Do not disturb, fullscreen, and ducking under media. Silent from the start, no loop is taken and the stream stays off.
- **`SoundLoopPitch`** (`src/renderer/soundbackend.h`), a third interface of the sound plugin: a loop's speed, and so its pitch. The PipeWire backend has it: `SoundMixer::setLoopRate()`, reached over one cycle like the gain, read between frames with a cubic. A loop whose rate never changes (the ambiance) still plays its own samples, exactly.
- **Without a loop** (no PipeWire backend, or a version 1 or 2 theme without `pull`, as Petal) the theme's tick follows the hand: 14 ticks to the notch, denser toward it, at the tick's own pace limit. A version 3 theme without `pull` gets Ember's.

## Tests

- `host.sound_mixer`: `aLoopsRateGlides` (an octave down, up again cycle by cycle with no step larger than the tone's own, and the slot's next loop at its own pitch).
- `renderer.feedback_backend`: `aSlideFollowsTheHand` (one loop, pitch and level up and down, quieter at rest, silent in the call that ends it, nothing after, gone with its player), `aSilentSlideIsSilent`, `aThemeWithoutASlideTicks`.
- `core.theme_assets` checks the file as a loop, and that a loop's seam is no larger than its other steps. `core.theme_format` has its loudness.

Run on Ubuntu 26.04 (Qt 6.10.2) in the local container. Not heard on a real output yet.

## Interface needs

- tick-tock-controls calls `slide()` by name, so it works with or without this change, in either order.
- tick-tock-shell's sound harness probe (`tools/sound/probe.cpp`) implements `SoundLoops` but not `SoundLoopPitch`: under it the slide loops at the file's own pitch. Forwarding the new interface there would show the pitch too.
