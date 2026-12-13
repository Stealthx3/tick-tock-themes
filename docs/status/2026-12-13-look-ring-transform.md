# 2026-12-13 look-ring-transform: Ember turns the rotating pull's ring by one transform

**Done**
- ThemedLook declares `turnsRingByTransform` (pie engine #117).
  - The turned level is drawn with one `Rotation` about its hub, by `PieController.ringTurn`.
  - `levels` keeps the slices' own angles and is not re-emitted on each move.
  - Icons, labels, badges and preview pills turn back by `−ringTurn`, so they stay upright.
  - The submenu chevron turns with the ring. The hub, its plate and the aim hand stay put; the hand adds the turn to the aimed slice.
  - If a host turns transform mode off, the look draws the turn from `levels` as before.
- The engine pin moves to 67848ab (#117).
- Tests:
  - `aRotatingPullTurnsTheRingAsOne` now checks transform mode: `levels` keeps its angles, the pulled slice is drawn at the pulled angle (60°, then 80°) and its labels are upright. A move re-emits nothing on `changed()`; the ticks turn with the ring; after `endPull` the slice is back at its own angle.
  - A new `timings` step, opt-in with `TICKTOCK_THEMES_TIMING=1`, prints the numbers below.

**Measured on the Dell** (nested `kwin_wayland --virtual`, OpenGL, Ember, two runs)

| | Before (`levels`) | After (transform) |
|---|---|---|
| A rotating pull of 132 moves, GUI thread | 651 / 668 ms | 18 / 19 ms |
| A move | 4.94 / 5.06 ms | 0.13 / 0.14 ms |
| A frame during the pull (sync + render), median | 0.7 ms | 0.1 ms |

- **Zoom notch:** GUI thread median 15.2 / 16.8 ms, max 21.6 ms; its frame's sync and render median 0.1–1.7 ms, max 4.9 ms. Unchanged here.
- **Aim change:** GUI thread median 4.3 ms, max 5.4 ms; frame 1.1 ms. Already under 8 ms.

**Open points**
- The zoom notch costs 15 to 22 ms, nearly all of it QML on the GUI thread: the look rebuilds its geometry from the new `levels`. Shape tessellation on the render thread costs under 5 ms. Bringing it under 8 ms means drawing a zoom notch as a scale while the geometry catches up, or caching per-slice geometry. That is a follow-up, to be profiled first.
- The first pull measured by tick-tock-controls includes its PullView (controls#77, which adds `ringTurn` itself). This build has the engine only.

**Interface needs:** none (the engine's #117 interface, `docs/looks.md` "ringTurn").
