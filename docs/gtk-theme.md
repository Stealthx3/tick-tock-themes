# Ember for GTK apps

The maintainer asked (2026-12-17): GTK apps need to fit Tick-Tock's theme. Everything is in `gtk/`, built from the TickTockEmber color scheme (`plasma/`), so Ember still has one source.

## What GTK apps looked like before

With Ember chosen, kde-gtk-config (Plasma's GTK settings service) keeps the GTK theme Breeze and writes the color scheme's colors into `~/.config/gtk-3.0/colors.css` and `gtk-4.0/colors.css`, which Breeze GTK reads at run time. So:

- **GTK 3 and plain GTK 4 apps** already looked like KDE apps under Ember: Breeze's widgets in Ember's colors, as Qt apps are (the Ember global theme keeps Breeze as the application style).
- **libadwaita apps** (most GNOME apps) ignore GTK themes and colors.css. They stayed Adwaita's dark gray, with the accent the portal reports snapped to the nearest of libadwaita's nine accents (yellow, #c88800, for Ember's amber).
- **Without kde-gtk-config's colors.css** (apps run as another user, or anywhere it is not read) Breeze GTK falls back to the colors it was built with: Breeze's blue.

## What Ember adds

| Part | Installed to | What it is |
|---|---|---|
| GTK theme `TickTockEmber` | `share/themes/TickTockEmber/` (`gtk-2.0`, `gtk-3.0`, `gtk-4.0`, `assets`) | Breeze GTK built with the TickTockEmber color scheme, the way Breeze GTK builds Breeze Dark from BreezeDark.colors |
| libadwaita's colors | `share/themes/TickTockEmber/libadwaita/colors.css` | libadwaita's color variables from the same scheme |
| The follower | `plugins/kf6/kded/ticktockgtk.so` | A kded module: selects the GTK theme and libadwaita's colors while TickTockEmber is the color scheme |

### The GTK theme

`gtk/breeze-gtk/` is an unchanged copy of Breeze GTK's `src/` (release in `gtk/breeze-gtk-version.txt`; LGPL-2.1-or-later, see `REUSE.toml`). The build (`gtk/CMakeLists.txt`) does what Breeze GTK's `build_theme.sh` does, with three additions in `gtk/ember/`:

1. `render_assets.py` reads `TickTockEmber.colors` and writes the color variables, the pictures and GTK 2's gtkrc; `sassc` compiles GTK 3's and GTK 4's sheets.
2. **`gtk-colors.cpp`** writes the colors kde-gtk-config would hand Breeze GTK for the scheme (every `*_breeze` name, read with KColorScheme as kde-gtk-config reads it), appended to both sheets. So the theme is exactly what a KDE session shows with Breeze GTK and Ember's colors, also where colors.css is not read. Breeze GTK leaves some (the header and title bar colors) to colors.css, and builds others differently (disabled fields).
3. **`modernize-gtk4.py`** rewrites GTK 4's sheet for GTK 4.16 and later: GTK 4.22 deprecates named colors and `alpha()`, `mix()`, `shade()`, `lighter()` and `darker()`, and warns about each of 1104 uses in Breeze's sheet when `GTK_DEBUG=css` is set. Ember's colors are fixed, so each use becomes its value, computed as GTK computes it; one `alpha(currentColor, …)` becomes a `color-mix()`. The `@define-color` lines stay, with values, for apps that look a named color up. One declaration and one alias in Breeze GTK 6.8 name colors nobody defines (the selection-mode header bar's, `unfocused_insensitive_color`); GTK already ignores them, and they are left out.

`gtk-dark.css` is the same sheet as `gtk.css`: Ember is dark only, and GTK 4 does not fall back to `gtk.css` when an app prefers dark.

**Nothing of Breeze's shapes changes.** The artbook draws no application controls; the global theme keeps Breeze as the application style for Qt apps (a placeholder until the artbook draws Ember's), and the classic list plate (p. 60) leaves an app's own menu as the app draws it. GTK apps therefore look as Qt apps do under Ember.

### libadwaita

libadwaita ignores the GTK theme; the one way to color it is the user's `~/.config/gtk-4.0/gtk.css`, as kde-gtk-config's own colors.css is added there. `colors.css` sets libadwaita's color variables (libadwaita 1.6 on) from the scheme, each with the role kde-gtk-config gives it in Plasma 6.9's "colorize Adwaita" option, so nothing jumps when that ships: windows the Window background, views, sidebars, cards, dialogs and popovers the View background, header bars the Header colors, the accent `DecorationFocus` with Ember's `accentLabel` on it, destructive and error `dangerLabel`, warning and success Breeze Dark's orange and green, active toggles the selection colors, borders the window text at 20 %. libadwaita keeps its own shapes and shades.

### Who chooses it: the follower

kde-gtk-config owns the GTK settings: the GTK theme is set only through its D-Bus call `org.kde.GtkConfig.setGtkTheme`, which System Settings' GTK page uses and which writes GTK 2's, 3's and 4's settings, gsettings and XSettings together. A global theme has no key for the GTK theme, and kde-gtk-config does not change it when the global theme or the color scheme changes.

The follower (`gtk/follower/`), a kded module loaded in every Plasma session, Tick-Tock's or not, watches kdeglobals' `[General] ColorScheme`, which both the Ember global themes and Look and Sound's "Ember also sets dark colors for apps" set:

- **TickTockEmber chosen:** it asks kde-gtk-config for the GTK theme TickTockEmber, remembers the theme it replaced, copies libadwaita's colors to `~/.config/gtk-4.0/ticktock-ember-libadwaita.css` and adds one `@import` line for it to `gtk.css`, beside kde-gtk-config's own (which kde-gtk-config keeps when it rewrites the file).
- **Another scheme chosen:** it brings back the GTK theme it replaced, if TickTockEmber is still the GTK theme, and removes its file and its line.
- **Only a change acts.** The last scheme seen is in `ticktockstaterc [GtkTheme]`, so a GTK theme the person picks while Ember is on stays theirs, also when they leave Ember. Before kde-gtk-config is up, it waits for its service.
- **Installing selects nothing:** with Breeze chosen nothing is written. With TickTockEmber already the scheme when the follower first runs, that choice is followed.
- Ember Still uses the same color scheme, so the same GTK theme; GTK's animations follow Plasma's animation speed through kde-gtk-config.
- Without kde-gtk-config the follower does nothing.

## Tests

- `tick-tock-themes.gtk.gtk3_theme`, `gtk.gtk4_theme`: both sheets (and `gtk-dark.css`) parse with no error and no warning under `GTK_DEBUG=css` (deprecations included), and with the theme chosen by name, 13 named colors apps and Breeze use (window, view, selection, focus, button, header, title bar, tooltip, error) are the color scheme's.
- `gtk.libadwaita`: libadwaita, dark, with the colors loaded at the user's priority, draws a window's background, a view's and a suggested button with the scheme's colors.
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
- **Title bar buttons** of GTK apps that draw their own (CSD) are Breeze GTK's, not KWin's: kde-gtk-config injects KWin's only for the theme named Breeze. They look the same while the window decoration is Breeze.
- GTK older than 4.16 cannot read `color-mix()` or CSS variables; the supported Plasma releases come with newer GTK.
