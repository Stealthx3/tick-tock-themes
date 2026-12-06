# Accessibility (release 1 plan task 7.1)

Pies: `ThemedLook` follows the pie engine's convention (`tick-tock-pie-engine` docs/accessibility.md): a pane for the pie, a popup menu per level, a menu item per slice (checkable for flips, selected and focused while aimed), the aimed slice announced politely, gaps and ghost levels ignored. The engine's AT-SPI survey covers it.

## System Settings modules (Look and Sound, Pies, The Timepiece, Notifications, The Table)

Plasma's KCM framework and Kirigami give every Qt Quick Controls item its role and, from its text, its name. What this repository adds:

- Every control has a non-empty name, proven by `tests/accessible_audit.h` in each settings test: the page is shown in a window and every shown interactive item (button, check box, radio button, combo box, slider, spin box, dial, editable text, tab, menu item, list item) must have a name on the accessibility bus. Read-only text and the parts inside a combo box are not controls.
- Icon-only buttons (slice rows, "Use pies in…", Timepiece order buttons) carry their action as `text`, which is also their tooltip, and are named by it.
- The volume sliders in Look and Sound are named ("Feedback volume", "Ambiance volume"): their form label is not on the slider.
- Pies: the pie chooser is "Pie to edit"; the three tabs are tab buttons; **the live preview** is a graphic named "Preview of the <pie> pie, <full pie | fan | half-fan>" with a description that it follows the list and takes no input; **the slice editor** rows are list items "Slice N: <name>", each row's buttons name their action and the slice ("Move X one place back", "Replace X", "Change icon of X…", "Reset icon of X", "Remove X"). Slice icons in a row are decorative (`Accessible.ignored`).
- Keyboard: nothing was added; every control is a standard focusable Qt Quick Controls item, reachable in the page's tab order. The preview takes no input and no focus.

Not checked by hand with Orca on the Dell: the audit proves names and roles, not the reading order. Hand check for the maintainer's sheet: open each page, Tab through it, and listen that every stop says what it is.
