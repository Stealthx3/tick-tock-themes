<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->

# 2026-12-16 reel-hidden-slices: the look makes nothing for a reel's items

The maintainer: "There is a noticeable lag when opening the A-Z reel from a pie."

- **Cause in this repository** (measured by tick-tock-home-search on the Dell's GPU, the real home pie, 233 apps, 3440x1440 at 1.25): the look made a whole slice, with its shapes, icon and label, for each item of the reel, all of them hidden, since tick-tock-controls draws the reel. The first frame came about 950 ms after the choice.
- **Now** a level that tick-tock-controls draws has no slices here (`ThemedLook.withoutUnseen`), so neither the slice items nor anything that walks them (`went`, `minorAngles`, the boundary ticks, the fits) does any work for it. The aim hand doesn't look for its slice there either.
- A pie hidden under a control keeps its slices, so Back brings it up as before.

**Items in the look**, a pie of four with a reel open over it:

| | before | now |
|---|---|---|
| reel of 12 | 299 | 71 |
| reel of 240 | 4631 | 71 |

**Time:** home-search measured the same change to the slice items alone: the first frame from about 950 to about 460 ms. This version also skips the walks; it was not timed by itself.

**Test:** `renderer.reel_items` counts the items: a reel of 240 must add exactly as many as one of 12, and Back must leave exactly the pie's. It fails on the old look.

**Interface needs:** none. The rest of the wait is tick-tock-home-search's own hidden copies, whose fix is theirs.
