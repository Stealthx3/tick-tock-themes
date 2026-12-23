<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# 2026-12-22: a control can draw the tick ring round itself (`controlDrawsRing`)

## Asked

The maintainer: the A to Z reel's tick ring comes apart from the reel during transitions.

## Cause

The ring round the reel is this look's `reelRing`, drawn in the PieView apart from the reel (tick-tock-controls' ReelView, in ControlLayer). It follows the control's zoom (`controlRingZoom`, `controlRingCenter`) but none of the stage's own motion: filmed on the Dell's GPU at 1.25, it stayed full size while the reel folded into its hub, went at once on Back and in the cross-fades while the reel was still there, and was there before the reel in a cross-fade in. Details and frames: tick-tock-controls' `docs/status/2026-12-22-reel-ring-text.md`.

## Done

`ThemedLook.controlDrawsRing` (default false): set, the look draws no `reelRing` round the open control, which draws the ring with the rest of itself. tick-tock-controls#114 sets it for its reel and draws the same band, rim and ticks from `theme.shape` inside the reel. MorphRing is unchanged: it still has the ring while the pie's ring turns into the reel's, or back (`ringDrawn`), and the reel draws none meanwhile.

## Checked

tick-tock-controls' `renderer.morph` (`theRingStaysWithTheReel`, all rows), `renderer.musichost` and `renderer.controlhost` with this branch; this repository's tests on the Ubuntu image (see the PR).

## Interface

New property `controlDrawsRing` on ThemedLook, asked for by name (its change signal) by tick-tock-controls; nothing else changes. An older controls module never sets it, so its looks are as before.
