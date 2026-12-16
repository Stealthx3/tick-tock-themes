# 2026-12-16 ember-app-icons: Ember's own icons for apps

The first of four parts of open point 24 (maintainer, 2026-12-16): what the Ember global theme still took from Breeze.

**Done**
- **Icon theme `org.ticktock.ember`**: 154 glyphs from the artbook's source for 312 icon names, over Breeze Dark (`docs/icons.md`, "App icons"; the list in `docs/app-icons.md`). `tools/generate-app-icons.sh` makes it from `icons/ember-apps/app-glyphs.js`. That file is a stand-in: the merged set replaces it, and running the tool again is all the swap takes.
- **Theme format:** the optional key `icons.apps`. Ember names its icon theme; no other theme takes it from Ember.
- **`ThemeIcon`** draws an app with the active theme's icon, in the label's color, whatever Plasma's icon theme is. It finds snaps' and AppImages' icons given as a path, and takes an app id (`app`) for the few apps whose icon name says nothing.
- **Look and Sound:** "Ember's app icons", on by default (`[Theme] AppIcons`). Off, every app shows the icon it came with, also where Ember's icon theme is Plasma's.
- **The Ember global theme** names the icon theme in its defaults. Nothing is applied by installing.
- Tests: `renderer.app_icons` (new), `core.theme_format` `icons`, `host.settings_module` `theAppIconsSwitch`, `plasma.global_theme`.

**Interface needs**
- Search (tick-tock-home-search), the tray (tick-tock-timepiece) and the overview's group badges (tick-tock-windows) draw app icons with other items. Each needs a small change to use `ThemeIcon`.
- A menu item has no field for its app. Until it does, a pie shows the own icon of an app that shares its icon name or borrows a common one (KDE Connect's SMS app, Printers).

**Still Breeze's** (open point 24): the splash, until the next part; cursors, the window decoration, the widget style, the lock screen and the logout screen, which no source draws yet.

**Next:** the Plasma splash, the boot splash and the login screen, each as Ember and Ember Still.
