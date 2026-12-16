# 2026-12-16 reel-ring-zoom: the ring round a reel is moved, not drawn again

Round 30: "A-Z reel zoom is still incredibly laggy".

**Done**
- `ThemedLook`'s ring round a reel (band, rim, ticks) is drawn once, round its own centre, at the size it appears at. A zoom only moves and scales it. Before, every notch rebuilt three shapes and every tick's path.
- `controlRingZoom` on the look: the zoom the ring is drawn at while the control eases, set by whoever draws the control; and `controlRingCenter`, its centre then, since a control near a screen's edge moves as it grows. Unset, both follow the engine.
- The ring follows the engine's own geometry for a control (`controlCenter`, `controlRadius`, `controlZoom`) where there is one, else the pie's zoom as before.
- `controller.levels` is read once per change, in `sync()`. The ring read it again on every change, and each read converts every item.
- Tests: `aReelKeepsTheTickRing` (never redrawn on a zoom), `aControlsOwnZoomMovesOnlyTheRing` (in the middle, at an edge and near a corner), and `reelZoomTimings` (`TICKTOCK_THEMES_TIMING=1`).

**Measured** on the Dell, a reel of 240 items, 48 notches 40 ms apart, in a nested KWin, three runs each, old and new in turn (medians):

| one notch | before | now |
|---|---|---|
| handling it, GUI thread | 4.5 ms (worst 13) | 1.6 ms (worst 7.6) |
| render thread | 0.09 ms | 0.10 ms |
| frames drawn over the run | 133 | 181 |

Setting `controlRingZoom` alone, as a control easing does every frame: 0.014 ms.

**Next:** of the 1.6 ms left, about 1.2 is the engine: the zoom, and making its list of 240 items. Its own signal for a control's zoom (tick-tock-pie-engine#124, pinned here now) avoids that once tick-tock-controls turns it on (`separateControlZoom`).
