## Animation speed steps as numbers: in review (branch `speed-steps`)

The maintainer asked that the settings panel "quantify animation speed changes" as 0.5×, 1×, 1.5×, 2× and disabled (2026-12-16). The number is the speed, so 2× takes half the time. The stored names do not change.

- Look and Sound offers Disabled, 0.5×, 1×, 1.5× and 2× for All effects and for each effect. An effect's own row keeps Same as all effects first. 1× is the default (`standard`).
- Stored as before: `off`, `slower`, `standard`, `fast`, `faster`. `slow` is no longer offered; a stored one is shown as 0.5× and stays in the file until the person picks a speed.
- The numbers follow the person's locale ("1,5×" in German). A screen reader also gets the words ("half speed", "normal speed"), and each effect's row now has a name of its own.
- The factors are in each component's own parser: `fast` becomes 2/3 and `slow` becomes 2, in pull requests of the same name in pie-engine, controls, timepiece, notifications, windows and table. The page works with older versions of them.
- Test: `host.settings_module` (`speedsAreNumbers`) covers the labels, what each choice stores, an old `slow`, the spoken words and the German format. `host.accessible_source` also checks the speed rows.
- Open points: none. Interface needs: none.
