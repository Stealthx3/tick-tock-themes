# Accessibility (release 1 plan task 7.1)

Pies: `ThemedLook` follows the pie engine's convention (`tick-tock-pie-engine` docs/accessibility.md): a pane for the pie, a popup menu per level, a menu item per slice (checkable for flips, selected and focused while aimed), the aimed slice announced politely, gaps and ghost levels ignored. The engine's AT-SPI survey covers it.

## System Settings modules (Pies, Timepiece, Table, Pie Input, Pie Animations, Tick-Tock Sounds, Tick-Tock Notifications)

Plasma's KCM framework and Kirigami give every Qt Quick Controls item its role and, from its text, its name. What this repository adds:

- Every control has a non-empty name, proven by `tests/accessible_audit.h` in each settings test: the page is shown in a window and every shown interactive item (button, check box, radio button, combo box, slider, spin box, dial, editable text, tab, menu item, list item) must have a name on the accessibility bus. Read-only text and the parts inside a combo box are not controls.
- Icon-only buttons (slice rows, "Use pies in…", Timepiece order buttons) carry their action as `text`, which is also their tooltip, and are named by it.
- The volume sliders in Tick-Tock Sounds are named ("All sounds", one per category such as "Pies", and each sound's own): their form label is not on the slider.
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

## Second pass (release 1 plan 7.1, 2026-12-11)

What changed since 2026-12-06, and how each is read:

- **The list form** (rule 2.41; drawn as one glass plate since #128 and #129): the level is a popup menu named after what opened it, each row a menu item named by its label, a gap row not read, a dimmed row disabled, the aimed row selected and focused. A row now reads a slice's badge in its description, as a pie slice does: it was dropped, since the list does not draw badges. `second_theme::aListIsReadAsAMenu`.
- **The rotating pull** (#126): the ring turns as one drawing; its slices keep their menu items and names, and what the hub says is the engine's description (`slicesFollowTheAccessibilityConvention`).
- **The Pies preview's dims** (LW-40, #132): the preview is one named picture, so the dims are read on the slice list: a row the live pie dimmed when last shown says "Dimmed in the live pie: <reason>" in its description, and the picture's description says it dims as the live pie did. `settings_pies::thePreviewDimsWhatTheLivePieDims`.
- **The sound volumes and play buttons** (#116, #123): "All sounds", one slider per category named by it, each sound's own slider and its "Play <sound>" button; `settings_module::thePageLoads` checks every slider is named and no two share a name, with every level shown, before the runtime audit.
- **Other new controls** (Icon order rows #105, the Table's "One shared Table card" #117, Pies' "Forget a context pie's slot positions" #118): named, by `accessible_source_test` and each page's runtime audit.
