# The themed list as designed (2026-12-17, branch `themed-list-look`)

Round 33, fault 2 from the maintainer's use of the installed build: the Shift+right-click list (rule 2.41) works but lacks its look. It showed plain rows with a hairline between them, with no header, check boxes, icons or shortcuts. The handover's "Open, for the work" had it waiting for the pie engine's list layout, which tick-tock-pie-engine#130 now gives.

Rule 2.42 and plate p. 60 (artbook ed. 5.17): "The list shares the pie's theme." ThemedLook now draws, from the theme's own colours and sizes from the plate's generator (`menuList` in the artbook's mockup generator) at the pie's zoom:

- **One rounded plate** (16, the plate's; Petal keeps its own corner) with the disc's glass, as before.
- **The header** in the room the engine leaves (`headerHeight`): the target's name, the level's line below it in `labelMuted` and a rule of 25 ticks with every sixth long, like the clock's (`tick`, `tickMinor`).
- **Separators** as rows of 30 ticks with every fifth long, in the room the engine leaves before a row (`rowY`). A named section's name is at the right in the accent, in capitals.
- **Each row:**
  - the aimed row inset with rounded corners (8) in the accent;
  - on the left, a check box for a flip row, a radio dot for a radio option (filled for the current choice, drawn dark on the accent while aimed) or the item's icon (`ThemeIcon`, the app's own where it names one);
  - the label, semi-bold while aimed;
  - the shortcut on the right in `labelMuted`;
  - a submenu's chevron as a drawn stroke;
  - a disabled row dims its parts, not the plate.
- **Rows sit where the engine hit-tests them** (`rowY`). An engine without it gets rows one after the other and no header, as before.

Nothing new in the theme format: every colour is one the theme already has.

- **Tests:** `renderer.second_theme`:
  - `theThemedListIsDrawnAsDesigned` (Ember and Petal): plate p. 60's folder menu. It checks the header, its 25 ticks, the separator rows and the section's name, radio dots and check boxes with their states, icons and shortcuts, and every row inside the plate, where the engine hit-tests it and clear of the row or header above. It is skipped with an engine before #130.
  - `theListFormIsDrawn`: the chevron's margin now scales with the zoom.
  - The plate and glass tests (`aListIsItsPlate`, `aDisabledRowKeepsTheListsPlate`) pass unchanged.
  - The engine pin moves to #130's commit.
- **Pictures:** with the integration session. Today's list from the context-pies e2e, the same list after, and plate p. 60's menu drawn by Ember and Petal.

## Open points

- The plate's rows are 38 high, the engine's 32 (its PLACEHOLDER `listRowHeight`). The look follows the engine.
- The header's second line is the level's `description` (for a file, its type). The plate shows "List mode · Shift with right-click" there, which reads as the plate's caption, so the look does not write that.
- Rule 2.25's separators and sections in a pie (rim ticks, amber arcs) are not drawn yet; the engine carries them now.

## Interface needs

- tick-tock-pie-engine#130 first (the pin is its branch's commit, which stays in main's history when it merges).
- tick-tock-context-pies' list branch sends the separators, sections and radio options from apps' menus.
