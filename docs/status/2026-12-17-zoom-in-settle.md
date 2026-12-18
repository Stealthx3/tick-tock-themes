# Zooming in settles without a hitch (2026-12-17, branch `perf/zoom-in-settle`)

Round 34: zooming in on the home pie was not smooth on the Dell. The round 31 and 32 runs of the smoothness harness showed 62 to 66 ms gaps on zoom-in; zoom-out had evened out.

**Measured first** (tick-tock-shell `tools/smoothness`, `home --only pie-zoom`, 3440x1440 at 1.25 and 120 Hz in a headless KWin, KWin's Scale effect off, the clock held up; a preloaded sampler for the threads). The long frame was not the zoom itself: its eight notches drew at 120 Hz. It was the one frame after it settles, when the look is drawn again at the new zoom:

- The GUI thread rebuilt for 13 to 15 ms, as known (2026-12-15).
- Then the sync took 14 to 30 ms, with the GUI thread waiting. Half the render thread's samples there were `QQuickPaintedItem` making and clearing an image of each `TextureFill`'s size. Every slice has one, and Ember hides them all (no grain). Qt leaves a hidden item's node out of the scene but still asks the item for one, so every hidden fill was painted at the new size. More pixels after zooming in, fewer after zooming out: that is why zoom-in was worse.
- A third of what was left on both threads was fontconfig finding a font for each new text size. Most of those texts were hidden too: the slices' labels under their icons, the badges' counts, the nodes' names, the lists' headers. Zooming back out returns to sizes already found.

**Done**

- `TextureFill`: out of sight, it is neither painted nor laid out. Its sector is made, and it is painted, as it shows. Nothing visible changes.
- `ThemedLook`'s `HeldText` (labels, badge counts, nodes' names and letters, lists' headers): a hidden text keeps the size it had and takes its own as it shows, in the same frame. Seen texts follow the zoom as before.
- Tests:
  - `renderer.texture_fill`: a hidden fill is not painted, not even when its whole sector changes. Shown, it is painted once, at its new size. It fails on main (painted while hidden) and passes here.
  - `renderer.second_theme` `aHiddenTextKeepsItsSize`: a hidden label keeps its size through a zoom, a seen one follows the fit, and the hidden one has its size the moment it shows. It fails on main.

**Measured on the Dell**, main and this branch in turn, medians over the runs:

| | main (15 runs) | this branch (12 runs) |
|---|---|---|
| zoom-in, longest gap | 64.4 ms | 16.7 ms |
| zoom-out, longest gap | 37.3 ms | 17.0 ms |
| zoom-in, render thread most per frame (the settle's sync) | 20.3 ms | 2.7 ms |
| zoom-in, GUI thread most per frame (the settle's rebuild) | 14.9 ms | 11.6 ms |
| zoom-in, frames dropped | 10 | 1 |

## Open points

- The settle's GUI rebuild is still 9 to 12 ms (2026-12-15's open point). After a zoom in, part of it is still fontconfig for the seen texts' new sizes (the hub's name and line), on both threads.
- The harness counts a gap as a stutter when work was done in it, also when the picture did not move. A gap that ends with the settle can count or not depending on where the frames before it fell.

**Interface needs:** none.
