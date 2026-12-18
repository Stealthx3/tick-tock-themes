# Ember's Qt widget style: TickTockEmber

The maintainer decided (2026-12-17): Qt apps get Ember's own controls through a Breeze-based Qt style, so they match GTK apps, which got them in `gtk/ember/_controls.scss` (docs/gtk-theme.md, "Ember's controls"). Everything is in `src/host/style/`.

## What it is

`TickTockEmber` is a `QProxyStyle` over Breeze. Breeze is found at run time (`QStyleFactory::create("Breeze")`), so nothing of Breeze is copied or built against: a Breeze update is followed as it comes. The style draws only what artbook edition 5.17 draws, the same list as the GTK theme; every other call goes to Breeze untouched.

- **Installed to** `<Qt plugins>/styles/ticktockember.so` (key `TickTockEmber`).
- **Chosen by** the Ember and Ember Still global themes: `[kdeglobals][KDE] widgetStyle=TickTockEmber` in their defaults. It also shows in System Settings → Colors & Themes → Application Style, beside Breeze. Installing selects nothing.
- **Without Breeze** the style draws Ember's controls over Fusion and says so once on the app's output (`org.ticktock.themes.style`): "the Qt widget style Breeze is not installed, so Ember's controls are drawn over Fusion instead". Plasma also falls back to Breeze by itself when a named style is missing, so a package without the plugin still gets Breeze.
- **Colors** come from the widget's palette (the color scheme, through Plasma's platform theme) and, for the destructive red, KColorScheme's negative text. Nothing is hard-coded: the style follows Ember Still, another color scheme and a custom accent color. Amber is the palette's highlight (the scheme's selection color, which Plasma's accent color sets), the dark text on it the highlighted text (Ember's `accentLabel`).

## What it draws

| Control | Artbook | In Qt |
|---|---|---|
| Check box | p. 60 | 14 px in Breeze's 20 px cell, 2 px outline in the label at 60 % (amber under the pointer, 25 % disabled), 3 px corners; checked: solid amber with a dark tick, partial: a dark dash; disabled: amber at 40 %. Also check boxes in lists and trees (item views) |
| Radio | p. 60 | 14 px ring; chosen: a solid amber dot, no inner dot |
| Menu plate | p. 60 | the window color, rounded 16, a hairline (the label at 14 %); 7 px from its edge to the rows (the hairline and the 6 px inset) |
| Menu rows | p. 60 | 30 high, 2 px apart; the aimed row solid amber, rounded 8, its label dark and semi-bold, its shortcut and submenu arrow dark, its icon in its selected colors; its check box dark with an amber tick, its radio a dark dot; disabled rows the label at 38 % |
| Menu separator | p. 60 | a row of ticks every 10 px, every fifth long (6 px at 40 % against 3 px at 15 %), 14 px from the plate's edge; a section (`QMenu::addSection`) has its name in small amber capitals at the end of the row |
| Toggled button | p. 104 (chips) | checked push and tool buttons, flat ones included: an amber outline and amber text on an amber tint (15 %); round ones (`_kde_round_button`, p. 104's weekdays) solid amber with dark text |
| Pressed button | p. 91 | the warm dark of the pressed Timepiece button (amber at 12 % over the window) with an amber rim |
| Default button | p. 32 (Apply) | solid amber with a dark bold label; buttons that can become the default (auto-default buttons in dialogs) are measured for the bold label |
| Destructive button | p. 41 (Alert) | buttons in a `QDialogButtonBox`'s destructive role (Discard): dangerLabel on its own tint (12 %), outline 60 %, full under the pointer |
| Corners of buttons, fields, combo boxes and spin boxes | p. 104 | 8 px (the maintainer's choice, 2026-12-17, as in the GTK theme): push and tool buttons, line edits, combo boxes and spin boxes, in every state, Breeze's frame shadow and focus outline with them |

The buttons Ember draws itself (toggled, pressed, default, destructive) have Breeze's frame inset and the same 8 px corners as Breeze's own, so a button keeps its outline as it changes state. The numbers are the GTK theme's; the source of each is in the comments of `emberstyle.cpp`.

### How the 8 px corners are drawn

Breeze rounds every frame with one fixed radius (5 px, a constant in Breeze) through `QPainter::drawRoundedRect`: the frame, its one-pixel shadow and its hover and focus outline are all such rounded rectangles. For buttons, line edits, combo boxes and spin boxes the style lets Breeze draw into a layer (`emberlayer.cpp`) whose paint engine passes every call on unchanged, except that a rounded rectangle of Breeze's radius (4 to 5.5 px: one closed figure of lines and four quarter circles of one radius) is drawn 3 px rounder: 5 becomes 8 at the frame's outer edge, 4.5 becomes 7.5 at a stroke's middle. Everything else Breeze draws there (arrows, icons, labels) passes through as it is, so Breeze keeps its colors, states and animations, and the frame, its shadow and its focus outline keep lining up. The layer is drawn at the painter's device pixel ratio (and any scaling, as Qt Quick's style items have), so it stays sharp. Breeze's other controls (tabs, scroll bars, sliders, progress bars, check box cells, tool tips, menus' item views) are not passed through it.

Still Breeze's, as in the GTK theme: scroll bars, sliders, progress bars, tabs, tooltips, the menu bar, combo boxes' lists, item view selection, group boxes, tool bars and title bars, and every metric outside menus. Line edits, combo boxes and spin boxes are Breeze's but for their 8 px corners.

### Where it differs from the GTK theme

Since 2026-12-18 the GTK theme follows this style wherever the two differ (the maintainer: "the accompanying GTK theme should look as close to the qt theme as possible"; docs/gtk-theme.md, "Matching the Qt style"). What is left:

- **Switches.** Qt Widgets has no switch: KDE's widget apps use check boxes. Qt Quick's switches are drawn by qqc2-desktop-style itself (below); GTK keeps the artbook's.
- **The search field's amber caret and glyph** (p. 63) are drawn in neither toolkit: a line edit's caret is the text color in Qt, and a style cannot reach it without a palette change for every field, so GTK dropped them too.
- **Combo box lists** stay Breeze's lists (Breeze draws them as item views), where GTK 3 draws them as menus.
- **Resting round buttons** (`_kde_round_button`, not toggled) are Breeze's buttons with 8 px corners in Qt, circles in GTK (`.circular`).

## Qt Quick apps (System Settings, Kirigami apps)

KDE's Qt Quick Controls (qqc2-desktop-style) ask the widget style to draw some controls and draw the others themselves in QML with Kirigami's colors. Checked with qqc2-desktop-style 6.24 (Ubuntu, Plasma 6.6), Debian 13's (Plasma 6.3) and 6.33 (Arch, Plasma 6.8):

| Control | Drawn by | Ember's? |
|---|---|---|
| CheckBox, RadioButton, CheckDelegate and RadioDelegate indicators, a menu item's check box | the style (`CE_CheckBox`, `CE_RadioButton`) | yes |
| Button: default (`Accessible.defaultButton`), toggled, pressed | the style (`CE_PushButton`, label included) | yes, the default's dark bold label too |
| ToolButton: toggled, pressed | the style (`CC_ToolButton`) | yes |
| Menu padding | the style (`PM_MenuHMargin`, `PM_MenuVMargin`) | yes (7 px) |
| Menu plate and rows | QML (`Menu.qml`, `MenuItem.qml`): Kirigami's rounded rectangle, a translucent amber row with an outline, light text | no |
| MenuSeparator | QML: a Kirigami line | no |
| Switch | QML (`SwitchIndicator.qml`): the track half amber when on, a dark knob both ways | no: Ember's has a light knob off, amber with a dark knob on |
| Destructive buttons | not passed to the style (no role in `StyleItem`) | no |

What does not follow can only change in qqc2-desktop-style (not forked here) or in the apps. A disabled Qt Quick control comes with its palette in Kirigami's disabled colors; the style takes the application's palette for it then, so a disabled checked box is dim amber, as in widget apps.

A Qt Quick window that is not active hands the style Kirigami's inactive colors; under Ember they are the same as the active ones but for the selection, which Plasma dims in inactive windows (the color scheme's `ChangeSelectionColor`). So in an inactive System Settings window a checked box is a dimmer amber, as its selected list row is.

## Tests

- `tick-tock-themes.host.qt_style` (offscreen, with the TickTockEmber color scheme): the plugin loads by its key and sits over Breeze (skipped where Breeze is not installed); without Breeze it is Fusion with the warning; a checked and a partial box are solid amber with a dark mark and nothing light, an unchecked one is the outline; a chosen radio is a solid dot; a menu's corners are clear and its hairline drawn, rows are 34 apart, the aimed row is solid amber and rounded with dark text and a dark check box, a row not aimed has light text and no amber, a separator's ticks are 10 px apart with every fifth long and stronger, a section's name is amber; a toggled button and a flat toggled tool button are chips, a round toggle is solid amber, a pressed button is the warm dark with an amber rim, the default button is amber with a dark label and room for it in bold, a destructive button is dangerLabel on its tint; a resting button is pixel for pixel Breeze's away from its corners; buttons (resting, default, toggled), line edits (also focused), combo boxes (also editable), spin boxes and tool buttons have 8 px corners, with nothing drawn outside the curve (frame, shadow and focus outline: on a white window, where Breeze's faint shadow shows) and straight edges reaching it, also at a device pixel ratio of 2 and sharp there; and in Qt Quick Controls (where qqc2-desktop-style is installed, else skipped) a checked box, a chosen radio and the default button as above. `TICKTOCK_QT_STYLE_TEST_DUMP=<folder>` keeps the pictures it checks.
- `tick-tock-themes.plasma.global_theme`: both global themes set `widgetStyle=TickTockEmber`.
- CI's `qt-style` job builds and runs it on Arch Linux with Breeze and qqc2-desktop-style, without Plasma.
- `tools/qt-style-gallery` (built with the tests, not installed) shows every control in Qt Widgets and, with `--qml`, in Qt Quick Controls; `--widget-style Breeze` for comparison, `--shot <folder>` for pictures.

## Keeping up

- **A Breeze release** is followed by itself. Breeze's internal drawing goes around the proxy where Breeze calls itself (its tool button panels, its menu items' check boxes), which is why the style replaces whole menu items and tool button panels; if Breeze changes how it draws a resting control, nothing here changes. Look at the gallery after a Breeze release.
- **qqc2-desktop-style** may start asking the style for more (menus, switches): Ember's menu items would then apply as they are.
