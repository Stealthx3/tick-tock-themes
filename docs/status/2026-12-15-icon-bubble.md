# 2026-12-15 icon-bubble: the bubble comes as soon as an Ember icon is below normal

The look's half of tick-tock-pie-engine#120 (the maintainer, 2026-12-13: the per-slice icon bubble "needs a more liberal range" and "to account for the DPI scaling").

**Done**
- Ember sets `shape.minIconSize` to 33.6, its normal icon (`labels.size` 14 × `labels.icon` 2.4). It was the default, 16. PieView hands it to the engine as the look's `minIconSize`; a theme change does so too.
- The bar, the bubble's icon, its margin and its gap past the rim follow the engine's `perceivedScale` and `previewMargin`, instead of a fixed 6 px.
- The bubble goes by the icon **at rest**. Aiming draws Ember's icon at 30.2 px and the opening scales it; by the drawn size, every aim at normal size would have shown a bubble.
- The bubble's icon is never below the bar: at 28 px it would have been smaller than the icon it stands for.
- A hubless fan's name plate makes room for the bubble only where an icon drawn there gets one. It went by a rough chord estimate, which at the new bar also moved the plate for a fan of six, whose icons are normal.
- Engine pin: 39699a0 (#120).
- Tests (`renderer.second_theme`): `theBubbleStartsBelowTheNormalIcon` (normal, one notch smaller, much smaller, larger, larger text), `thePlateMakesRoomOnlyForABubble` (six, eight). `iconsFitTheirSlices` now waits out the fade before it says "no bubble"; it had passed without checking.

**Measured: icons at rest, zoom 1, normal text size**

| Form | Icon | Bubble when aimed |
|---|---|---|
| Full pie, 4 to 8 slices | 33.6 px | no |
| Edge fan, 4 or 6 slices | 33.6 px | no |
| Edge fan, 8 slices | 24 to 26 px | yes, new |
| Clock fan (under the Timepiece's clock), 6 / 8 slices | 28 / 19 to 21 px | yes, new |
| Corner fan, 4 slices | 24 to 26 px | yes, new |
| Corner fan, 6 / 8 slices | 15 to 17 / 10 to 12 px | yes (as before where under 16) |

**Open points, for the maintainer**
- Narrow fans are always below normal, so the Timepiece's fan and other fans of eight now show the bubble at ordinary size, and a hubless one's name plate sits 52 px further out (66 px past the rim, not the looks spec's 14). If that is too much, a bar of 24 (the engine's default) leaves edge fans of eight alone.
- With text larger than 10 pt, the bar rises with it, so a full pie at zoom 1 shows the bubble too (11 pt: 37 px against a 33.6 px icon).

**Interface needs:** none.
