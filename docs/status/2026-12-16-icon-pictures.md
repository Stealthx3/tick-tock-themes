<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# 2026-12-16 icon-pictures: a new size no longer stops the pie

The home pie stood still for about 100 ms at the end of a zoom. `ThemeIcon` looked for every icon's file again and drew it at the new size, all of them in one frame, with the GUI thread and the render thread both waiting.

**Done** (`src/renderer/themeicon.*`)
- **An icon with a new size keeps its picture, scaled,** until it has stood still for 50 ms (a technical value, not a motion time). During a zoom the pie is drawn scaled anyway, so it looks as it did.
- **The new pictures are drawn one by one** on the GUI thread, between its events, and all the icons that wait change in the same frame.
- **An icon's first picture is drawn before the frame is synchronized,** not during it, so the render thread keeps moving what it moves.
- **No painter:** the picture goes to the graphics card as it is. `QPainter` handed even these small fills to other threads and waited for them, 1 ms an icon.
- A new color tints the picture there is; the file is not read again. Another icon, and one whose picture is a speck (under 16 pixels), are drawn at once, as before.

**Changes for others:** an icon whose `width` is animated is drawn once, at the end, instead of in every frame. While it grows it is as soft as a scaled picture. It is no `QQuickPaintedItem` any more: `picture()` gives what it shows.

**Tests:** `renderer.icon_pictures`: the old picture at a new size and then the new one, two icons changing in the same frame, nothing drawn while an icon grows, what is drawn at once, icons that go or hide while they wait. The first, the second and the last fail on the code before this.

**Measured** (the Dell's GPU, the real home pie, 3440x1440 at 1.25 and 120 Hz, medians of three runs; before is main of the same day with tick-tock-controls#96 and #97 and tick-tock-home-search#111):

| | Before | Now |
|---|---|---|
| Zoom in, its end: both threads stand still | 58 ms | 13 ms |
| Zoom in: frames dropped | 12 | 7 |
| Zoom out: longest gap between frames | 42 ms | 13 ms |
| Zoom out: frames dropped | 4 | 1 |

The gap still counted at the end of zooming in (58 ms, before 105) is mostly no hang: a pie that stands still draws a frame only every 40 ms. What is left of the work there is the names' new font sizes, 13 ms.

**Interface needs:** none.
