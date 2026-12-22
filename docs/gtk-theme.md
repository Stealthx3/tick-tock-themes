# Ember for GTK apps

The maintainer asked (2026-12-17): GTK apps need to fit Tick-Tock's theme. Everything is in `gtk/`, built from the TickTockEmber color scheme (`plasma/`), so Ember still has one source.

## What GTK apps looked like before

With Ember chosen, kde-gtk-config (Plasma's GTK settings service) keeps the GTK theme Breeze and writes the color scheme's colors into `~/.config/gtk-3.0/colors.css` and `gtk-4.0/colors.css`, which Breeze GTK reads at run time. So:

- **GTK 3 and plain GTK 4 apps** already looked like KDE apps under Ember: Breeze's widgets in Ember's colors, as Qt apps were then (the Ember global theme kept Breeze as the application style; it now chooses TickTockEmber, docs/qt-style.md).
- **libadwaita apps** (most GNOME apps) ignore GTK themes and colors.css. They stayed Adwaita's dark gray, with the accent the portal reports snapped to the nearest of libadwaita's nine accents (yellow, #c88800, for Ember's amber).
- **Without kde-gtk-config's colors.css** (apps run as another user, or anywhere it is not read) Breeze GTK falls back to the colors it was built with: Breeze's blue.

## What Ember adds

| Part | Installed to | What it is |
|---|---|---|
| GTK theme `TickTockEmber` | `share/themes/TickTockEmber/` (`gtk-2.0`, `gtk-3.0`, `gtk-4.0`, `assets`) | Breeze GTK built with the TickTockEmber color scheme, the way Breeze GTK builds Breeze Dark from BreezeDark.colors |
| Ember for libadwaita | `share/themes/TickTockEmber/libadwaita/ember.css` | libadwaita's color variables from the same scheme, and Ember's controls |
| The follower | `plugins/kf6/kded/ticktockgtk.so` | A kded module: selects the GTK theme and libadwaita's colors while TickTockEmber is the color scheme |

### The GTK theme

`gtk/breeze-gtk/` is an unchanged copy of Breeze GTK's `src/` (release in `gtk/breeze-gtk-version.txt`; LGPL-2.1-or-later, see `REUSE.toml`). The build (`gtk/CMakeLists.txt`) does what Breeze GTK's `build_theme.sh` does, from Breeze's own entry files (`gtkN/gtk.scss`, read at configure time), with four additions in `gtk/ember/`:

1. `render_assets.py` reads `TickTockEmber.colors` and writes the color variables, the pictures and GTK 2's gtkrc; `sassc` compiles GTK 3's and GTK 4's sheets.
2. **`gtk-colors.cpp`** writes the colors kde-gtk-config would hand Breeze GTK for the scheme (every `*_breeze` name, read with KColorScheme as kde-gtk-config reads it), appended to both sheets. So the theme is exactly what a KDE session shows with Breeze GTK and Ember's colors, also where colors.css is not read. Breeze GTK leaves some (the header and title bar colors) to colors.css, and builds others differently (disabled fields).
3. **`modernize-gtk4.py`** rewrites GTK 4's sheet for GTK 4.16 and later: GTK 4.22 deprecates named colors and `alpha()`, `mix()`, `shade()`, `lighter()` and `darker()`, and warns about each of 1104 uses in Breeze's sheet when `GTK_DEBUG=css` is set. Ember's colors are fixed, so each use becomes its value, computed as GTK computes it; one `alpha(currentColor, …)` becomes a `color-mix()`. The `@define-color` lines stay, with values, for apps that look a named color up. One declaration and one alias in Breeze GTK 6.8 name colors nobody defines (the selection-mode header bar's, `unfocused_insensitive_color`); GTK already ignores them, and they are left out.

4. **`_controls.scss`**: Ember's own controls, below.

`gtk-dark.css` is the same sheet as `gtk.css`: Ember is dark only, and GTK 4 does not fall back to `gtk.css` when an app prefers dark.

### Ember's controls

The maintainer chose (2026-12-17): "Also Ember's own controls". Where the artbook (edition 5.17) draws a control, GTK draws it that way (`gtk/ember/_controls.scss`); everything else stays Breeze's.

| Control | Artbook | In the theme |
|---|---|---|
| Check box | p. 60 (classic list) | 14 px, 2 px outline in the label at 60 %, 3 px corners; checked: solid amber with Qt's dark tick (a dash when partial; `assets/ember-*-symbolic.svg`); disabled: amber at 40 %, the mark at 60 % |
| Radio | p. 60 | 14 px ring; chosen: a solid amber dot, no inner dot |
| Menu | p. 60 | a plate on the window color, rounded 16 with a hairline (label at 14 %); rows 30 high inset 6 px; shortcuts in the label at 60 % (30 % disabled); 8 px between a row's check box and its label, 14 px boxes; the aimed row solid amber, rounded 8, its label dark and semi-bold, its shortcut, arrow, check box and dot dark |
| Menu separator | p. 60 | a row of ticks every 10 px, every fifth long (6 px at 40 %, the others 3 px at 15 %), 14 px from the plate's edge; a section's name (GTK 4's popover menus) in small amber capitals |
| Switch | p. 55, 100, 104 | a pill 26 high; off: the label at 18 % with a light knob; on: amber with a dark knob |
| Corners of fields and buttons | p. 104 (dropdowns, time fields), p. 60 (rows) | 8 px: buttons, entries, combo boxes and spin boxes (Breeze GTK's one corner radius `$r` is 8 px in the build; what Qt leaves to Breeze gets Breeze's 1.25 mm back, below) |
| Toggled button | p. 104 (screen chips) | amber outline and text on an amber tint (15 %); round ones (p. 104's weekdays) solid amber with dark text; disabled: tint 8 %, outline 40 %, label 50 % (round: amber at 40 %, label 60 %) |
| Pressed button | p. 91 (the Timepiece button) | the warm dark of the pressed clock (amber at 12 % over the window), amber rim |
| Hover and focus | p. 91, p. 63 | an amber rim (Breeze's already) |
| Main action | p. 32 (Apply) | solid amber, dark bold label: the suggested action and, as in Qt, the default button (not in libadwaita) |
| Destructive action | p. 41 (Alert) | dangerLabel on its own faint tint (12 %), outline 60 %; under the pointer or focused the outline whole; pressed the tint 20 % |

Still Breeze's, as the artbook draws no such control and the Qt style leaves them to Breeze: scroll bars, sliders (scales), progress bars, spin buttons, notebook tabs, tooltips, header bars, tree views and list selection, and the window title buttons; where Breeze GTK draws them differently from Breeze in Qt, they follow Qt (below). One change there: GTK 4's scroll bar sliders are 2 px narrower than Breeze GTK draws them, because Breeze's margins make GTK 4.22 measure a negative size and warn.

Qt apps get the same controls from the Qt style TickTockEmber (docs/qt-style.md), which the Ember global themes choose.

### Matching the Qt style

The maintainer's rule (2026-12-18): "As a general rule, the accompanying GTK theme should look as close to the qt theme as possible." Where the GTK theme and the Qt style TickTockEmber differ in a control, font, size, corner, spacing or color, GTK follows Qt; what GTK cannot do is listed below. The comparison is made with `tools/qt-style-gallery` and `tools/gtk-style-gallery` (the same controls in Qt Widgets, GTK 3, GTK 4 and libadwaita; `shoot.sh` takes the pictures under a fresh X server). The whole inventory, control by control, is in `docs/status/2026-12-18-gtk-match-qt.md`. What changed:

| Control | Qt (TickTockEmber over Breeze) | GTK now |
|---|---|---|
| Font | Inter Medium 11.5 pt | the same: the follower writes 11.5 where kde-gtk-config wrote 12 (below, "Fonts") |
| Check box | 14 px; a 2 px tick and dash with round ends | 14 px (was 16), the same tick and dash (were Breeze's thin tick and three dots) |
| Check box and radio in menus | 14 px, 8 px from the label | the same (were 18 px, 6 px from it, in GTK 3) |
| Menu shortcuts | the label at 60 %, disabled 30 % | the same (were 55 %, and in GTK 4 halved again) |
| Menu separators | ticks 14 px from the plate's edge; short ticks only between the long ones | the same (GTK 3's were 1 px further in; short ticks lay under the long ones) |
| Section names | small amber capitals | the same in GTK 4's popover menus (were gray at half strength) |
| Default button | solid amber, dark bold label | the same (was a plain button) |
| Disabled toggled buttons | tint 8 %, outline 40 %, label 50 %; round: amber at 40 % | the same (were tint 15 % and a gray label; round ones amber on amber) |
| Destructive button | outline whole when focused, tint 20 % pressed | the same (was the pressed button's warm dark) |
| Search field | caret and glyph in the text's colors | the same (were amber) |
| Corners of selections, progress bars, sliders, tooltips, level bars, OSD tool bars | Breeze's (5 px) | Breeze GTK's 1.25 mm (were Ember's 8 px) |
| Slider and progress fill | the accent at 70 % over the window, a darker rim | the same (was 50 % with an amber rim) |
| Tabs | the ones not chosen a shade darker than the window; Breeze's corners on each | the same (were lighter, square) |

### Fonts

The Ember global themes set Inter Medium 11.5 pt (docs/plasma-theme.md). kde-gtk-config passes Plasma's font to GTK in whole points (it writes `QFont::pointSize()`), so GTK apps drew 12 pt beside Qt's 11.5. GTK (Pango) takes fractional sizes, so the follower (`gtk/follower/gtkfontsize.h`) writes the exact size wherever kde-gtk-config has just written the rounded size of the font kdeglobals names: GTK 3's and 4's `settings.ini` (`Inter, Medium 11.5`), GTK 2's `~/.gtkrc-2.0`, xsettingsd's configuration (and xsettingsd rereads it) and gsettings' `font-name` and `document-font-name` (`Inter Medium 11.5`, which Wayland apps read). It acts a moment after kde-gtk-config: when kded starts, when the font changes, after the Ember fonts are announced, and whenever gsettings' font changes. A GTK font set another way (another family or size) is left alone, whole sizes need nothing, and any font, not only Ember's, gets its exact size. The theme sets no font: the size and family stay the person's System Settings choice, for both toolkits.

### libadwaita

libadwaita ignores the GTK theme; the one way to reach it is the user's `~/.config/gtk-4.0/gtk.css`, as kde-gtk-config's own colors.css is added there. `ember.css` sets libadwaita's color variables (libadwaita 1.6 on) from the scheme, each with the role kde-gtk-config gives it in Plasma 6.9's "colorize Adwaita" option, so nothing jumps when that ships: windows the Window background, views, sidebars, cards, dialogs and popovers the View background, header bars the Header colors, the accent `DecorationFocus` with Ember's `accentLabel` on it, destructive and error `dangerLabel`, warning and success Breeze Dark's orange and green, active toggles the selection colors, borders the window text at 20 %. Then come Ember's controls, the same layer as the theme's compiled alone: user CSS outranks both libadwaita's sheet and the GTK theme, so check boxes, radios, switches, menus, toggled, pressed, main and destructive buttons read the same in libadwaita apps, while their sizes, corners and everything else stay libadwaita's. The check marks stay libadwaita's glyphs (a copy in `~/.config` cannot reach the theme's pictures), in Ember's colors.

### Who chooses it: the follower

kde-gtk-config owns the GTK settings: the GTK theme is set only through its D-Bus call `org.kde.GtkConfig.setGtkTheme`, which System Settings' GTK page uses and which writes GTK 2's, 3's and 4's settings, gsettings and XSettings together. A global theme has no key for the GTK theme, and kde-gtk-config does not change it when the global theme or the color scheme changes.

The follower (`gtk/follower/`), a kded module loaded in every Plasma session, Tick-Tock's or not, watches kdeglobals' `[General] ColorScheme`, which both the Ember global themes and Look and Sound's "Ember also sets dark colors for apps" set:

- **TickTockEmber chosen:** it asks kde-gtk-config for the GTK theme TickTockEmber, remembers the theme it replaced, copies `ember.css` to `~/.config/gtk-4.0/ticktock-ember-libadwaita.css` and adds one `@import` line for it to `gtk.css`, beside kde-gtk-config's own (which kde-gtk-config keeps when it rewrites the file).
- **Another scheme chosen:** it brings back the GTK theme it replaced, if TickTockEmber is still the GTK theme, and removes its file and its line.
- **Only a change acts.** The last scheme seen is in `ticktockstaterc [GtkTheme]`, so a GTK theme the person picks while Ember is on stays theirs, also when they leave Ember. Before kde-gtk-config is up, it waits for its service.
- **Installing selects nothing:** with Breeze chosen nothing is written. With TickTockEmber already the scheme when the follower first runs, that choice is followed.
- Ember Still uses the same color scheme, so the same GTK theme; GTK's animations follow Plasma's animation speed through kde-gtk-config.
- Without kde-gtk-config the follower does nothing.

## Tests

- `tick-tock-themes.gtk.gtk3_theme`, `gtk.gtk4_theme`: both sheets (and `gtk-dark.css`) parse with no error and no warning under `GTK_DEBUG=css` (deprecations included), and with the theme chosen by name, 13 named colors apps and Breeze use (window, view, selection, focus, button, header, title bar, tooltip, error) are the color scheme's. Ember's controls as drawn: a checked box solid amber with no light tick, an unchecked one an outline, a chosen radio a solid amber dot, a switch on amber with a dark knob and off a light knob without amber, a toggled button amber, an aimed menu row solid amber (GTK 3: rounded 8 with dark text; GTK 4: 30 high), and in GTK 4 a menu separator as a row of ticks.
- `gtk.libadwaita`: libadwaita, dark, with the colors loaded at the user's priority, draws a window's background, a view's and a suggested button with the scheme's colors, a chosen radio as a solid amber dot and a switch on with a dark knob.
- `gtk.font_size`: where kde-gtk-config wrote Inter Medium 11.5 as 12 (in each place's own form, as kde-gtk-config 6.6 writes them), the follower writes 11.5; whole sizes and a GTK font set another way stay.
- `gtk.follower`: installing selects nothing; choosing Ember applies, Breeze removes and restores; the replaced theme comes back; the person's own choice stays; it waits for kde-gtk-config; the import line is kept once and a stale copy renewed.
- They need GTK's development files and a display (`xvfb-run`); CI's `gtk` job runs them on Arch Linux.

## Keeping up

- **A Breeze GTK release:** `tools/update-breeze-gtk.sh v6.x.y` renews the copy; build, run the GTK tests (the GTK 4 test fails on any new deprecated use the rewrite does not know) and compare pictures. Between 6.6.4 and 6.8.4 thirteen files changed by 90 lines.
- **A GTK release** that deprecates more: the GTK 4 test shows it; extend `modernize-gtk4.py`.
- **kde-gtk-config** adding or renaming colors: `gtk-colors.cpp` follows its list (Plasma 6.9's, which adds `placeholder_text_color` and takes disabled header text from the Disabled colors); a name Breeze uses and nobody defines shows in the GTK 4 build's output.
- **libadwaita** renaming its variables: the libadwaita test shows it.

## Not covered

- **Flatpak apps** see neither the host's GTK themes nor, unless allowed, `~/.config/gtk-4.0`. A Flatpak GTK 3 app gets Adwaita where it got Breeze from Flathub's Breeze theme extension; libadwaita Flatpaks with access to `xdg-config/gtk-4.0` get Ember's colors from the copy.
- **A custom accent color** chosen in Plasma while TickTockEmber is the scheme reaches GTK 3 apps (through colors.css) but not GTK 4 or libadwaita apps, whose Ember colors are fixed.
- **Another GTK theme picked by hand** while TickTockEmber is the scheme still gets Ember's controls in GTK 4 apps, from the libadwaita file in the user's gtk.css.
- **Title bar buttons** of GTK apps that draw their own (CSD) are Breeze GTK's, not KWin's: kde-gtk-config injects KWin's only for the theme named Breeze. They look the same while the window decoration is Breeze.
- **What GTK cannot match in Qt** (the list in `docs/status/2026-12-18-gtk-match-qt.md`): text drawn a little lighter than Qt draws the same Inter Medium (each toolkit's rasterizer); spin buttons' − and + side by side (Qt's arrows are stacked: GTK lays them out itself); popover menus' arrow toward their button, and a section's name on its own line under the ticks (Qt sets it at the end of the tick row); frames' labels at the left of their line (Qt's group boxes center a bold title); combo box lists as menus in GTK 3 (Qt shows a list); switches (Qt Widgets has none; Qt Quick's are qqc2-desktop-style's).
- GTK older than 4.16 cannot read `color-mix()` or CSS variables; the supported Plasma releases come with newer GTK. There the GTK 4 and libadwaita tests skip (77) and say so: KDE neon's images, on Ubuntu 24.04, have GTK 4.14 and libadwaita 1.5. Under them a GTK 4 app loses the one `color-mix()` declaration (shortcut text in popover menus is not dimmed), and libadwaita apps still get Ember's colors from the `@define-color` lines (the drawing checks passed there; docs/status/2026-12-22-gtk-floor.md).
