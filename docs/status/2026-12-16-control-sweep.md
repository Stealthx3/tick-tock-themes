<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# 2026-12-16 control-sweep: what the controls need to unroll, and a whole pie at the end of Back

The look's last part of the morph from a pie to a control (the maintainer, 2026-12-16, as the motion study shows it), before tick-tock-controls turns it on. Nothing visible changes until then.

**Done**
- **`MorphSweep`** (`shaders/morphsweep.frag`), for tick-tock-controls, beside `MorphPiece`: it uncovers a drawing both ways round from the chosen slice, such as a color wheel's hues or a dial's ridges. It shows a picture of the part meanwhile, moved by the render thread, and the part itself before and after.
- **`controlRingShown`** on the look: the tick ring round a control that is no reel, for the reel of players the music control opens.
- **On the way back, the slice's own icon slides in over the accent.** The ring takes the slice from the control's `MorphPiece` as soon as that is home; before, the piece covered the icon to the end.
- **The pie no longer blinks as Back ends.** Its slices were invisible under the ring, and Qt builds such a shape one frame after it shows. They are see-through now and stay built.
- `MorphPiece` was cut off where its part lies outside the control's radius (the music control's progress).

**Tests:** `renderer.morph_look`: `theSlicesAreThereAsTheRingGoes`, `theTickRingGoesRoundAnyControlThatAsks`; `renderer.morph_ring`: `aPartIsUncoveredAndThenItself`. Both on Qt's null graphics backend and on the software renderer.

**Not measured here:** on a GPU. Seen in films of all six controls with software OpenGL, with tick-tock-controls' part.

**Interface needs:** tick-tock-controls uses `MorphSweep` and sets `controlRingShown`; it needs this change first.
