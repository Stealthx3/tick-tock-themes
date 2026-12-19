# A hollow ring names its slice at the slice (2026-12-18, branch `feat/name-at-slice`)

Change 5 of the file pie proposal, approved by the maintainer: "names beside the slices". It replaces the decision of 2026-12-04 that names show only in the hub, for pies whose hub's text is on a plate below the ring.

- **Before:** the slices of a hollow ring (a file, an image, a text selection, a small widget) are icons, and the name of the aimed one was on the plate below the ring, up to 400 px from the slice.
- **Now** the pill at the aimed slice, which showed a larger icon, has the name beside it, and the slice's own line below the name. It runs outward from the slice; where the ring is at the top or the foot of the screen it goes inside the ring.
- **The plate** names the target until a slice is aimed, and is away meanwhile. It is as near the ring as a fan's without bubbles.
- A pie with its hub in the middle keeps the name there, 54 px from every slice, and The Timepiece's fans keep their plate.
- **Test:** `renderer.second_theme` `aHollowRingNamesItsSliceThere`, in the middle of the screen and at its top.

## Open points

- The name's size (17 px) and the pill's padding are PLACEHOLDERS until the looks spec has them.

## Interface needs

None.
