# Ember's icon theme stops hiding Breeze's more specific icons, and 31 more names (2026-12-18, branch `fix/icon-audit`)

From the icon audit (the maintainer, 2026-12-18): icons "missapplied, missing entirely, or lacking a custom icon provided by the theme".

## What was wrong

KDE looks a name up in one icon theme at a time, and in each it drops the name's last parts until something matches. With Ember chosen, Ember's `folder` therefore answered for `folder-red` and `folder-documents`, its `edit-find` for `edit-find-replace`, its `network-wireless` for every Wi-Fi strength (a weak signal looked full), and System Settings' own icon for Power Management, Users and the other `preferences-system-*` pages. Breeze was never asked. `docs/icons.md` said these stay Breeze's; they did not.

## What was done

- **`icons/breeze-names.txt`**: the 415 Breeze names that Ember's shorter ones would hide, written by `tools/update-breeze-names.py` from an installed Breeze. The build links each to Breeze's own file (`breeze/<context>/<size>` in the theme, relative to Breeze beside it; nothing is copied). `-symbolic` names are left out on purpose: there the shorter name is right. Run the tool after changing `freedesktop.txt` or `aliases.txt`.
- **31 more freedesktop names** where Ember has the same picture as Breeze, in its own line: Edit, About, calendar, mail, headphones, the clock, colors, keyboard and others. Names where Ember's picture is a different one (Save, Cancel, Properties, Desktop) wait for the maintainer.
- **`tt-` names in the icon theme**, so Plasma and settings pages draw them in the text color. hicolor's files are black.
- **The pie editor's slice list** drew Ember's glyphs black on a dark page. They take the text color, with any icon theme.
- **`IconSource`** treats `edit-copy-symbolic` as `edit-copy`, as KDE's icon lookup does.

## Tests

- `renderer.glyph_parity`, new `noNameOfEmberHidesBreezes`: each listed name is a link in a folder of `index.theme`, none is Ember's own, Ember's folders come first, and the Breeze installed on the test machine has no hidden name left (a few are allowed, for a newer Breeze).
- `renderer.glyph_parity`: each `tt-` glyph is found under its own name.
- `host.settings_pies`: the slice list's Ember glyphs take the text color.

## Open points

- Level variants, Copy to, Undo, Cancel, folder kinds and the other missing drawings: the icon audit's contact sheet, for the maintainer.
