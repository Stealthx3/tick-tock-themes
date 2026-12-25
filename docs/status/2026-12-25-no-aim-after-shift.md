# A ring moved off its content: the test's pointer rests there first (2026-12-25, branch `test/no-aim-after-shift`)

The maintainer decided: when a pie has to shift to fit on screen, nothing is aimed until the pointer moves. The pie engine does it (tick-tock-pie-engine#139, `aimWaitsForMotion()`). For a hollow ring pushed off its content, the engine takes the pointer's first report on that content as where the pointer rests, and that report aims nothing.

- **Change (test only):** `renderer.second_theme`'s `aHollowRingNamesItsSliceThere` summons the ring at the top of the window, where it is pushed down off its content, and then jumped the pointer straight onto slice 0, which lies over the content. With the engine change, that first report is the pointer resting and aims nothing, so the test waited for slice 0 in vain. The pointer now first rests on the content's middle, as a person's does after the right-click, then aims every slice as before. The engine's own tests check that nothing is aimed at rest.
- **Pins:** the extra first move only aims a slice early with the pie engine before tick-tock-pie-engine#139, so this should pass with either pin (run only with #139); with #139 and without this change, `second_theme` fails in both images.
- **Runs:** the whole-shell build (tick-tock-shell main, each component at its main, with this branch, tick-tock-pie-engine#139 and the same day's table branch), in the shell CI's Ubuntu 26.04 and 26.10 images (podman): `renderer.second_theme` passes 5 of 5 runs per image. The full ctest once per image passed every other themes test.
- **Users:** not affected (test only).

Open points: none. Interface needs: none.
