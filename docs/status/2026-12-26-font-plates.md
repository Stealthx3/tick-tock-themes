# Ember's font set beyond the lock screen (2026-12-26, branch `feat/font-plates`)

The font plates (artbook 5.20 pp. 33, 34, 37, 45, 56; hand-off plates em-fonts-1/2). The maintainer approved the direction from pictures on 2026-12-26: Figtree for text, Sora for names and titles, IBM Plex Mono for shortcuts and fixed width. The decisions are in the planning folder's Font-plates-2026-12-25/PLAN.md, and the table of what uses which is in `docs/fonts.md`.

## Done

- **Global theme (`defaults.in`):**
  - General, menu, toolbar and small text in Figtree Medium (11.5 and 9 pt, the maintainer: "11.5 pt Medium").
  - Window titles in Sora SemiBold, fixed width in IBM Plex Mono Regular 10 pt.
  - Every font string ends in its style name, because of fonts-sora's wrong weights.
  - The GTK theme follower also takes `fixed` out when Ember is left.
- **Theme format:** an optional `fonts` block (`display`, `hub`, `label`, `detail`; family, style, weight). It is version 2 on and documented in `docs/theme-format.md`.
  - Ember sets Sora SemiBold for the hub's name, Figtree Bold for slice labels and Figtree Medium for the line under a name.
  - ThemedLook uses each face only where its family is installed. Otherwise the text keeps the system font and the weights it had, so other themes are unchanged.
- **`SystemFonts` (new QML singleton):** the system's fixed-width font, from `QFontDatabase::systemFont`. It follows a change at once.
  - The list form's row shortcuts use it.
  - tick-tock-home-search and tick-tock-timepiece use it for their fixed text.
- **Qt style and GTK:** menu shortcuts in the fixed-width face; the menu row widens by what that face needs. GTK header bar titles are in Sora SemiBold.
- **Konsole:** Ember's Konsole profile (`konsole/TickTockEmber.profile`, IBM Plex Mono).
  - The GTK theme follower makes it Konsole's default while Ember is chosen, and takes it away once Ember is left.
  - A profile the person chose stays.
- **Startup:** the splash word and the boot splash name in Sora Light, the login screen in Figtree. Inter is the fallback everywhere.
- **Fonts shipped:** Sora Light and SemiBold join `fonts/sora/` for Fedora. `fonts/figtree/` holds Figtree 2.0.3, unchanged; its 14 static faces are installed by `TICKTOCK_THEMES_FIGTREE` (on). All are under the OFL 1.1, with entries in `REUSE.toml`.
- **Tests:**
  - `plasma.global_theme` (`defaultsSetEmberFonts`).
  - `gtk.ember_fonts` (the fixed font; `konsoleFollowsEmber`, `thePersonsKonsoleProfileStays`).

## Open points

None here. The other components follow in their own PRs: the lock screen (tick-tock-shell), the digital faces and the hotspot password (tick-tock-timepiece), the window overview's group names (tick-tock-windows), and calculator answers (tick-tock-home-search).

## Interface needs

- `SystemFonts` (org.ticktock.themes) is new. tick-tock-home-search and tick-tock-timepiece use it, so this PR goes first.
