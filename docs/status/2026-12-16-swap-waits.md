# A swap between two programs waits (2026-12-16, branch `swap-waits`)

For the approved motion study "From a context pie to the home pie". The two pies belong to two programs, so neither knows when the other one is on the screen. Two new properties of `ThemedLook`, both set by a host and without effect otherwise:

- **`swapHolds`** (the pie that gives way): after the fold the empty disc and the hub stay as long as the host leaves its surface up. `closeDone()` comes at the fold's end as before.
- **`swapAt`** (the pie that takes the place; milliseconds since 1970): until then the pie is open and takes its input but is not seen, so that it does not cover the fold on a fast machine. It is drawn meanwhile, so the first frame that is seen has nothing left to make.
- **Tests:** `renderer.second_theme` `aSwapBetweenProgramsWaits`.

tick-tock-context-pies and tick-tock-home-search use them (branches `context-to-home`). Stands on the branch `dimmed-slice-says-why`, since both change `ThemedLook.qml`.
