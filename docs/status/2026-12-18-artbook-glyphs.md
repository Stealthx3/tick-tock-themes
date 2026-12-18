# Every glyph of the artbook's icon set, in the shell and in Plasma (2026-12-18, branch `feat/artbook-glyphs`)

The maintainer asked for Ember's icon set to hold every icon the latest artbook (edition 5.17) draws, and for the Plasma bundle and the shell to have the same icons. In the home pie's Apps level, Internet, Office, Media, Games, Tools and All apps showed Breeze's icons.

## What was done

- **Inventory.** Every glyph on the artbook's icon pages (section 1.2, pp. 18 and 19: 187 slices; p. 17 shows a sample) was read from the PDF's own vectors (`pdftocairo -svg`) and matched to Ember's files by drawing both. The plates are pictures (JPEG) drawn from the same set; the band glyphs seen on them are listed too. The table, label by label with its page, is in `docs/icons.md`; its data is `icons/artbook-ed517.json`.
- **46 glyphs drawn** from those vectors on Ember's grid (24 units, 2-unit stroke, round caps and joins, circles and rounded rectangles as such): power actions (Lock, Log out, Sleep, Hibernate, Restart), app categories (Office, Tools) and Terminal, Cut, Paste, Select all, Open in new tab, Private window, Bookmark, Add to Favorites, Add to Table, Permissions, the window pie's desktop and screen glyphs, New, Mirror, Extend, Arrange, Only this, Night light, presence (Online, Away, Busy), sorting, Hide, Manage and the map glyphs. Three placeholders the artbook now draws took the artbook's shape: `tt-lock` (Lock in place), `tt-widgetactions` (also App actions) and `tt-overlayonly`. The power action Lock is `tt-lockscreen`.
- **One source, three sets.** The build makes, from the `tt-` files:
  - the icon theme `org.ticktock.ember`: every glyph in `glyphs/`, and 113 freedesktop names in `actions`, `categories`, `devices`, `places`, `preferences` and `status` (`icons/freedesktop.txt`), listed in its `index.theme`; Breeze Dark stays the fallback;
  - the Plasma style's `icons/` (system, audio, network, notification, preferences, media and others; `icons/plasma-style.txt`).
- **In the shell**, with Tick-Tock's own theme, a freedesktop name the icon theme draws a glyph for draws the same glyph (`IconSource::resolve`), unless it is an app's icon. App icons and kinds already came from the icon theme (`AppIcons`).
- **An open pie follows the desktop's icon theme.** Pies already followed the theme source and `[Theme] AppIcons` live. A change of Plasma's icon theme (System Settings, or another global theme) did not reach a pie that was open: `IconSource` now draws again on the platform theme's ThemeChange.

## Tests

- `renderer.glyph_parity`: every glyph of the inventory is a `tt-` file and built; the icon theme has exactly the `tt-` set, the same drawings in the text color; each freedesktop name is a link to its glyph in a listed folder, none twice and none an app's; Qt finds each name in the icon theme and draws the glyph; each Plasma style element is there, 24 by 24, with its glyph's drawing.
- `renderer.home_level_icons` (new): the home pie's top level, Apps, Power and Settings, and the clock's fan with its Apps level, draw only Ember's glyphs; with Apps open, the theme source goes to Plasma's and back and the icons follow; the desktop's icon theme changes under an open pie and its icon follows.

## Open points

- The artbook draws one glyph each for Wi-Fi, volume and battery: their level variants, and the Plasma style's battery (drawn from parts), stay Breeze's.
- Placeholders still not in the artbook: Copy to, More, Wired network, Repeat one, Automatic, Balanced and Performance power, Bluetooth off and connected. Stand-ins with no artbook glyph in context pies: Link, Properties, Duplicate, Copy location, Undo and Redo.

## Interface needs

The users ask for the new names: tick-tock-home-search (Apps, Power, Settings), tick-tock-context-pies, tick-tock-timepiece, tick-tock-notifications and tick-tock-table, each in its own pull request after this one.
