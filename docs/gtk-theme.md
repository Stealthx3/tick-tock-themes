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
| Check box | p. 60 (classic list) | 14 px, 2 px outline in the label at 60 %, 3 px corners; checked: solid amber, dark tick |
| Radio | p. 60 | 14 px ring; chosen: a solid amber dot, no inner dot |
| Menu | p. 60 | a plate on the window color, rounded 16 with a hairline (label at 14 %); rows 30 high inset 6 px; the aimed row solid amber, rounded 8, its label dark and semi-bold, its shortcut, arrow, check box and dot dark |
| Menu separator | p. 60 | a row of ticks every 10 px, every fifth long |
| Switch | p. 55, 100, 104 | a pill 26 high; off: the label at 18 % with a light knob; on: amber with a dark knob |
| Corners of fields and buttons | p. 104 (dropdowns, time fields), p. 60 (rows) | 8 px, Breeze's one corner radius (`$r`) |
| Toggled button | p. 104 (screen chips) | amber outline and text on an amber tint; round ones (p. 104's weekdays) solid amber with dark text |
| Pressed button | p. 91 (the Timepiece button) | the warm dark of the pressed clock (amber at 12 % over the window), amber rim |
| Hover and focus | p. 91, p. 63 | an amber rim (Breeze's already) |
| Main action | p. 32 (Apply) | solid amber, dark bold label |
| Destructive action | p. 41 (Alert) | dangerLabel on its own faint tint |
| Text field | p. 63 (search field) | amber caret; a search field's glyph amber |

Still Breeze's, as the artbook draws no such control (only their corners follow the shared 8 px): scroll bars, sliders (scales), progress bars, spin buttons, notebook tabs, tooltips, header bars, tree views and list selection, and the window title buttons. One change there: GTK 4's scroll bar sliders are 2 px narrower than Breeze GTK draws them, because Breeze's margins make GTK 4.22 measure a negative size and warn.

Not applied:
- **Inter.** The artbook sets its type in Inter (p. 41), but the font is the person's System Settings choice, which kde-gtk-config passes to GTK and Qt alike. Setting it in the GTK theme would override that choice for GTK only. The place for it is the Ember global theme's fonts, for both toolkits.
- **The list's header and amber section names** (p. 60): GTK's menus have neither.
- **Qt apps** get the same controls from the Qt style TickTockEmber (docs/qt-style.md), which the Ember global themes choose.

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
- GTK older than 4.16 cannot read `color-mix()` or CSS variables; the supported Plasma releases come with newer GTK.
