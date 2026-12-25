# Settings pages hidden outside the Tick-Tock session (2026-12-25, branch `feat/settings-hide`)

Phase 2 of the plan to fold the Tick-Tock category into Plasma's System Settings categories (the maintainer, 2026-12-23; answers of 2026-12-25). Answer 6: Tick-Tock's pages are hidden in a plain Plasma session; search and "Show irrelevant modules" still find them.

## Done

- `TickTockModuleData` (`src/host/settingsmodule.h`): a `KCModuleData` whose `isRelevant()` is true only while `TICKTOCK_SESSION=1`, which tick-tock-shell's `tick-tock-session` already exports (and empties at the session's end). No shell change was needed.
- The five modules register it beside the module (`K_PLUGIN_FACTORY_WITH_JSON`), and their metadata gains `"X-KDE-System-Settings-Uses-ModuleData": true` and `"X-KDE-FormFactors": ["desktop", "handset", "tablet", "mediacenter"]`.
- They stay in the `ticktock` category. In a plain Plasma session every page in it is hidden, so System Settings drops the category too.
- Test: `host.settings_placement` (every module: the flag, the four form factors, a parent category; relevant with `TICKTOCK_SESSION=1`, hidden without it and with an emptied one).

## Next

Phase 4 moves the pages into Plasma's categories.

## Open points

None.

## Interface needs

None.
