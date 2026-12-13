# 2026-12-13 look-zoom-transform: a zoom is a scale, rebuilt once when it settles

The maintainer reported: "zoom is incredibly laggy" (the A–Z reel and the pies, Ember, 3440×1440 at 1.25, 120 Hz). Every zoom notch rebuilt the whole look from the engine's new sizes, which took 15 to 31 ms of QML on the GUI thread per notch on the Dell.

**Done**
- **A zoom is a scale.** While a zoom is under way, ThemedLook keeps drawing the geometry it has: `look.zoom` is now `drawnZoom`, the zoom that geometry was built at. The stage scales the drawn pie about its hub, easing to the controller's zoom.
  - Once no notch has come for the zoom's ease plus 120 ms, the levels are drawn at the new zoom once, and the scale is back to 1 in the same step, so nothing jumps.
  - A change of the number of levels, their forms or slice counts is drawn at once.
  - New: `zoomSettling` says a zoom is under way.
- **The tick ring round a control.** The ring round the A–Z reel follows the controller's levels and zoom as they are, outside the stage's zoom scale. The reel tick-tock-controls draws takes each notch's size at once, and so does its ring now. Before, the ring eased in and lagged the reel.
- **`Theme.controlRingOuter(radius, zoom)`**, the name integration approved: how far that ring reaches from the control's centre, hairline included (`radius × discOuter + edgeWidth × zoom / 2`; `radius` for petals). Controls places the reel's Back and More clear of it. Documented in `docs/theme-format.md`, under `shape`.
- **Tests**
  - `aZoomIsAScaleUntilItSettles`: three quick notches rebuild nothing; the drawn size follows the zoom by the scale alone; once settled, one rebuild at the same size on screen.
  - `aReelKeepsTheTickRing`: the ring's drawn radius equals the reel's radius at each notch, through the ease and after the settle; `controlRingOuter` matches it.
  - `waitUntilSettled` also waits for `zoomSettling`.
  - The `timings` step spins a zoom wheel. It waits in the event loop rather than `QTest::qWait`, whose 10 ms sleeps read as a busy GUI thread.

**Measured on the Dell** (nested `kwin_wayland --virtual`, OpenGL, Ember; a wheel spun through 8 notches in, then 8 out, 40 ms apart; "before" is main's ThemedLook in the same build)

| | Before | After |
|---|---|---|
| GUI thread busy at most, while zooming (in / out) | 45.4 / 30.6 ms | 4.3 / 3.0 ms |
| A notch's own call, median / max | 21.2 / 31.4 ms | 3.4 / 3.7 ms |
| The slowest frame while zooming (sync + render) | 9.6 ms | 0.2 ms |
| The one rebuild when the zoom settles | none (every notch was one) | 17 to 73 ms over three runs |

**Open points**
- **The settle rebuild** costs about as much as one of the old notches, larger when zoomed in. It comes once, after the zoom's ease and 120 ms without a notch, while nothing on screen moves. Making it cheaper (caching per-slice geometry) is a follow-up if it shows.
- **The lit slice:** while a zoom is under way it updates only when the zoom settles; the hub's name updates at once. Integration has accepted this for now.
- **An aim change:** 4 to 6 ms median on the GUI thread, 7.5 to 11.6 ms at most. Not changed here.
- **Other controls:** only the reel has a tick ring from the look. The dial draws its own.

**Interface needs:** `Theme.controlRingOuter(radius, zoom)`, new, for tick-tock-controls (integration approved the name).
