# 2026-12-16 ember-app-icons: Ember's own icons for apps

The first of four parts of open point 24 (maintainer, 2026-12-16): what the Ember global theme still took from Breeze.

**Done**
- **Icon theme `org.ticktock.ember`**, over Breeze Dark (`docs/app-icons.md`): the artbook's drawings for 107 apps, and for 13 kinds of apps. `icons/ember-apps/apps.json` maps them to the names apps are published under; `tools/generate-app-icons.sh` takes the drawings from the artbook's file and writes the rest. The drawings are a stand-in: the merged set comes in by running the tool on its file.
- **A kind's drawing goes to the person's default app** of that kind (browser, mail, files, terminal, text, video, music, pictures, PDF, archives, torrents, calendar, maps), and follows a change at once; the others of the kind keep their own icon (maintainer, 2026-12-16). The defaults are Plasma's (`src/renderer/defaultapps.h`). An app with a drawing of its own keeps it, default or not.
- **Icons of one's own** in `~/.local/share/icons/org.ticktock.ember` count as Ember's.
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
