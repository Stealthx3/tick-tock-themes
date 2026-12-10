# Accessibility (release 1 plan task 7.1)

Pies: `ThemedLook` follows the pie engine's convention (`tick-tock-pie-engine` docs/accessibility.md): a pane for the pie, a popup menu per level, a menu item per slice (checkable for flips, selected and focused while aimed), the aimed slice announced politely, gaps and ghost levels ignored. The engine's AT-SPI survey covers it.

## System Settings modules (Look and Sound, Pies, The Timepiece, Notifications, The Table)

Plasma's KCM framework and Kirigami give every Qt Quick Controls item its role and, from its text, its name. What this repository adds:

- Every control has a non-empty name, proven by `tests/accessible_audit.h` in each settings test: the page is shown in a window and every shown interactive item (button, check box, radio button, combo box, slider, spin box, dial, editable text, tab, menu item, list item) must have a name on the accessibility bus. Read-only text and the parts inside a combo box are not controls.
- Icon-only buttons (slice rows, "Use pies in…", Timepiece order buttons) carry their action as `text`, which is also their tooltip, and are named by it.
- The volume sliders in Look and Sound are named ("All sounds", one per category such as "Pies", and each sound's own): their form label is not on the slider.
- Pies: the pie chooser is "Pie to edit"; the three tabs are tab buttons; **the live preview** is a graphic named "Preview of the <pie> pie, <full pie | fan | half-fan>" with a description that it follows the list and takes no input; **the slice editor** rows are list items "Slice N: <name>", each row's buttons name their action and the slice ("Move X one place back", "Replace X", "Change icon of X…", "Reset icon of X", "Remove X"). Slice icons in a row are decorative (`Accessible.ignored`).
- Keyboard: nothing was added; every control is a standard focusable Qt Quick Controls item, reachable in the page's tab order. The preview takes no input and no focus.

Not checked by hand with Orca on the Dell: the audit proves names and roles, not the reading order. Hand check for the maintainer's sheet: open each page, Tab through it, and listen that every stop says what it is.

## Names are explicit (2026-12-06)

Older Qt and Kirigami (Plasma 6.3 on Debian 13) do not infer a control's accessible name from its text, and a page root has none. So every settings control sets `Accessible.name` itself (its text, or its form label), and each page root is a named pane ("Look and Sound", "Pies", "The Timepiece", "Notifications", "The Table"; the Pies editor is a named group). `tests/accessible_source_test.cpp` reads the QML sources and fails on any control or page without one, the same on every platform; the runtime audit (`accessible_audit.h`) stays as the check of what the bus really carries.

## Plasma outside the supported range

The runtime audit (`tests/accessible_audit.h`) is strict on every supported
Plasma. When `TICKTOCK_EXPECT_PLASMA=out-of-range` (the Plasma 6.3 job of
`tick-tock-shell`) the audit step is left out, with a message: the older Qt and
Kirigami build their accessible tree so that items are reported unnamed
although the QML sets the name. `accessible_source_test` still runs there and
proves that every control and page sets its name.
