<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# 2026-12-16 control-morph: the look's part of the morph from a pie to a control

Approved by the maintainer on 2026-12-16 ("Build the morph now actually."), as the motion study shows it. The second of three pull requests, after tick-tock-pie-engine#126. **Nothing visible changes until tick-tock-controls turns `PieController.controlMorph` on.**

**Done**
- **The gather, the hold and the way back** (`MorphRing.qml`, `shaders/morphring.frag`): the pie as one shader. The gaps close, switches that are on and red slices go into the ring, the chosen slice stays amber, a light runs round the ticks while the control isn't there. An edge fan opens to the full circle as it glides to the control's place. At its first frame it is the pie as drawn, to within edge smoothing.
- **It keeps moving while the GUI thread is busy.** One clock uniform runs the gather and the hold, so nothing has to be started in between; the slices' icons, the hub's name and the arriving icon are moved by Animator types.
- **`MorphPiece`**, for tick-tock-controls: the amber piece, from the slice to the control's own accent part (a sector, or a bar). It shares its geometry with the ring (`shaders/morph.glsl`), so the hand-over is exact (2 of 255 at most).
- **Four optional theme keys:** `animation.controlGather`, `controlHold`, `controlBecome`, `controlReturn` (`docs/theme-format.md`).
- **The cross-fade** (120 ms) where the ring can't be drawn: no shaders, the software renderer, petals (PLACEHOLDER: not in the study), a hollow ring, over 16 slices; and with effects off.
- **Qt Shader Tools**, at build time only and optional: without them configuring warns, and `ModuleInfo.shaders` is false. With them the compiled shaders are also installed, as `share/tick-tock/shaders/*.qsb`, for a package check.
- **Every way out leaves the pie whole:** Back in the gather, in the hold or as the control comes; input; a dismissal; another summon.

**Found and fixed on the way**
- **A pie's slices were thrown away and made again when a control opened or closed over it.** They stay now; the morph moves them. A submenu still makes every level again, on opening and on Back. Keeping them there would bring back `submenuRegrow`, which is never seen today, so it is the maintainer's to decide.
- **A binding loop on `folding`** (the Timepiece's tests, 30 times in one of them): with effects off a level left by Back was folded as it was made, and changed the list it was being made from. It leaves the list afterwards now.
- **A folded level was never taken off that list**, effects on or off: the list gives its delegates copies, and an entry was looked for by itself. An unseen pie stayed behind at each Back until the menu closed. Entries have a number now.

**An action that stays** (tick-tock-pie-engine#127)
- The flash the look prepares for its close is undone when the pie stays open, so a later Esc closes at once.
- `actionError` is part of what is announced; the hub shows it, since the engine puts it in the hub's line.
- The slice stays in the accent while its action is under way (`pending`).

**Tests**
- `renderer.morph_ring`: 30 or more frames in 300 ms of a blocked GUI thread, when one frame went out first; none when it did not.
- `renderer.morph_look`: the whole of it in the real look: the steps, seven ways of leaving, a fan from the clock, the cross-fades, nothing built again while it moves (`rebuildwatch.h`, from tick-tock-shell).
- Both run again on the software renderer.

**Measured:** on the Dell's GPU only the mechanism (a shader and an animator through a 300 ms block at 120 Hz: a frame about every 8 ms, none dropped). The wired look was tested and filmed with software OpenGL, at scale 1 and 1.25; not yet on a GPU.

**The real home pie** (Dell, 3440x1440 at 1.25 and 120 Hz, about 200 apps, medians of three runs, today's main against an earlier state of this branch with the reel's hidden slices gone; no shader compiler there, and no host turns the morph on yet, so this is not the morph's cost):

| | main | this branch |
|---|---|---|
| All apps: first frame after the click | 1094 ms | 641 ms |
| Frames dropped as it opens | 6 | 0 |
| Back from it: longest gap between frames | 39 ms | 11 ms |

**Interface needs**
- **tick-tock-controls:** sets `controlMorph`, makes its view after one frame, calls `controlReady()` no sooner than `controlBecome`'s delay, places a `MorphPiece` in each view. The ring draws no amber from `Ready` on.
- **tick-tock-shell:** `qt6-shadertools` (Arch), `qt6-shadertools-dev` (Debian, Ubuntu) in `ci/install-deps.sh` and `debian/control`.
