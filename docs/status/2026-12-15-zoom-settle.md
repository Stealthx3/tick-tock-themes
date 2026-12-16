# 2026-12-15 zoom-settle: the rebuild after a zoom does each fit once

The trade-off left by #137: once a zoom settles, the look rebuilds once, 17 to 73 ms on the GUI thread on the Dell.

**What the profile showed** (qmlprofiler, full pie of eight, one notch). Not missing caches but repeats. A settled zoom changes the drawn zoom and then every level, and each reaches a slice through a dozen properties in turn. Per settle and slice, the label was fitted 9 times and the icon's largest square (a binary search) found 6.5 times; the rim's tick paths were built 4 times.

**Done**
- `ThemedLook.build()` marks the time while new levels, and a new zoom, are put in. The label fit, the icon square and the tick paths hold their last value meanwhile and run once at the end.
- Test `noFitIsLeftBehind` (Ember, Petal): after zooming in and out, an aim and an opened submenu, every slice's fits equal what its geometry gives now.
- `settleTimings` (opt-in, `TICKTOCK_THEMES_TIMING=1`) times the rebuild alone.

**Measured on the Dell** (nested KWin, OpenGL, medians of six runs each, the CPU clock held up)

| | Before | After |
|---|---|---|
| Settle after one notch | 15.8 ms | 10.7 ms |
| Settle after 8 notches in | 46.7 ms | 33.9 ms (26.8 to 47.8: one run no better) |
| Settle after 8 notches out | 20.6 ms | 13.6 ms |
| While zooming, an aim change, a pull | unchanged | unchanged |

**Measuring on the Dell: hold the clock up.** Its governor drops the clock between measurements, and the same work then reads up to three times longer: an aim change reads 4.2 ms at full clock and 12 ms on an idle clock. Figures in the entries of 2026-12-13 mix the two. Compare only runs taken with idle-priority loops on the test's cores.

**Open point.** What is left is about 2,000 small bindings per rebuild, with no hot spot. Going below 8 ms would mean rebuilding slice by slice over several frames, each part scaled until its turn. Not worth its complexity unless the hitch is seen: it comes once, when nothing on screen moves.

**Interface needs:** none.
