# 2026-12-17 pie-tests-no-bus: tests that open a pie run with no session bus

`renderer.morph_look` and `renderer.morph_look_software` each segfaulted once in a parallel ctest run on the test laptop (round 32), and passed when run again.

**Cause:** a test with a session bus shares the one-pie rule with every other process on that bus (tick-tock-pie-engine `docs/one-pie.md`: the open pie's process owns `org.ticktock.ActivePie`, and a process that loses the name closes its pie). Run at the same time on one bus, as ctest `-j` does, `morph_look` and `morph_look_software` close each other's pies mid-test. The test whose pie closed then fails (`theTickRingGoesRoundAnyControlThatAsks`: the reel ring is not shown), and `inputEndsItAtOnce` asks for `level-0`, which is gone, and calls `isVisible()` on a null item: the segfault. Not stale objects: built from a fresh clone, it crashes the same way. CI and the podman images have no session bus, so only the in-process rule applies there and it never happens.

**Done**
- `tests/CMakeLists.txt`: every test here that opens a pie (`second_theme`, `morph_look`, `morph_look_software`, `reel_items`, `refused_look`, `app_slice_icons`, `settings_pies`) runs with `DBUS_SESSION_BUS_ADDRESS` set to a socket that does not exist, as in CI. Nothing outside the test can close its pie then, and its pies close no real open pie either. The same way as tick-tock-controls' `controlhost_test`.

**Tests**
- On the test laptop (Qt 6.11.2, no Qt Shader Tools, so the cross-fade path), with `morph_look_test` built from a fresh clone of main: four at a time (two of each backend) on one session bus, 16 runs, 16 bad (12 segfaults at `inputEndsItAtOnce`, 4 failures at `theTickRingGoesRoundAnyControlThatAsks`). Alone: passes.
- With this change, the same four at a time through ctest (its environment), on one session bus: 60 runs, 60 passed.
- In podman with no bus, four to six at a time under a CPU limit, before the change: Ubuntu 26.04 (Qt 6.10.2) 100, Debian 13 (Qt 6.8) 102, Arch (Qt 6.12, with the ring) 100, Arch with AddressSanitizer 80: all passed, no AddressSanitizer report.

**Open**
- The tests still crash, rather than fail, when a pie closes under them (`item("level-0")` is used without a check). Left as it is: with the bus gone nothing outside the test closes it.
