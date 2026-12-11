## Cross-repo follow-ups: strict casts, config read without ConfigChanged, per-PR status files (2026-12-11, in review)

From integration after pins round 22:

1. **Strict string casts.** `QT_NO_CAST_FROM_ASCII`, `QT_NO_CAST_TO_ASCII` and `QT_NO_URL_CAST_FROM_STRING` are now defined in the top-level `CMakeLists.txt` for every target, tests included, and in `tests/consumer`. `KDECompilerSettings` at ECM 6.13 already added them, and all 104 compile lines on the Dell carry them, so nothing needed fixing. Defining them ourselves keeps them on whatever ECM settings level comes.
2. **Settings written with `kwriteconfig6 --notify` (tick-tock-table#117).** KConfig sends ConfigChanged asynchronously, and the tool may exit before it goes out. Each of our three KConfigWatchers now also follows its file through `RcFileWatch` (new, `src/renderer/rcfilewatch.*`):
   - `ThemeSettings` (ticktockrc: theme, sound volumes). It already followed the file (table#99); that code moved into the helper.
   - `PlasmaStyle` (plasmarc: the "plasma" source's style).
   - `SettingBinding` (a settings page's control).

   The helper also waits for a config folder that doesn't exist yet, by watching its nearest existing ancestor; before, such a file was never followed. It ignores other files saved in the same folder.

   Tests:
   - `settings_binding` `aChangeWithoutNotifyLands` (new).
   - `second_theme` `plasmaStyleGivesColorsAndExtras`: a plasmarc write is now followed with no `reload()`.
   - `feedback_sounds` `aChangeWithoutNotifyLands` (already there).

   No test writes with `--notify` or waits for the signal.
3. **Per-PR status files.** From now on each PR adds `docs/status/<date>-<branch>.md`, like this one. `docs/status.md` keeps its old entries, with a header line pointing here.

Next: LW-40 with the pie engine (the Pies preview dims what the engine dims live), when it reaches this project.
