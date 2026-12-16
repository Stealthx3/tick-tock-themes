# A dimmed slice that is chosen says why (2026-12-16, branch `dimmed-slice-says-why`)

The maintainer's decision of 2026-12-16 and the approved motion study "A slice that can't be used says why". With tick-tock-pie-engine's `sliceRefused` (its branch of the same name); with an older engine nothing changes.

- **The sign:** the slice's rim flashes once where the rim flash of an aim is (Ember's band, else the line; round the petal in Petal), for `rimFlash`'s time and easing, in `colors.label` at 80 %, never the accent. It is drawn beside the slice, since a dimmed slice is drawn at a third of its strength, and made only when it is needed: opening a pie costs nothing more. With effects off it stands for the same time without a fade.
- **The words:** the hub's text already follows the engine's, with its own fade. A screen reader hears them once ("Music, Not available: Nothing is playing"), again at each further try, and nothing when the hub goes back to the pie's name.
- **No sound.**
- **Tests:** `renderer.refused_look` (new; skipped with an engine without the signal). `renderer.second_theme`: the flick at dimmed Music now ends with the hub reading Music.

## Open points

- The classic list has no hub, so a dimmed row that is clicked still shows nothing. Not in the study.
- PLACEHOLDER: the 80 % (the study's), and whether the time should be a theme's own.
