# Settings storage: ticktockrc conventions

**Decided (maintainer, 2026-12-01; decisions 18 and 45):** settings storage is hybrid. Every repository generates its own settings class with KConfigXT, and all of them write their own group in one file, `~/.config/ticktockrc`. This project (tick-tock-themes) keeps the list of groups and these conventions. A new group, or a change to a shared one, is a pull request to this file.

## Conventions

- **One file:** `ticktockrc`, opened as `KSharedConfig::openConfig(QStringLiteral("ticktockrc"))`; in a `.kcfg`, `<kcfgfile name="ticktockrc"/>`. KConfig's cascade applies: the user's `~/.config/ticktockrc` over system defaults in `$XDG_CONFIG_DIRS/ticktockrc` (for example `/etc/xdg/ticktockrc`, where a distribution or the session may ship defaults).
- **One top-level group per component**, named in CamelCase after what it configures, not after the repository (`[Home]`, not `[tick-tock-home-search]`). A component writes only its own group, and may read a shared group (below) but never writes it. **The one exception is Tick-Tock's System Settings modules** (tick-tock-themes, `src/host`; integration session, 2026-12-02). They may write any group, but only through its owner's installed `.kcfg` (the owner's keys, types, choices and defaults), and only the entries that schema declares. A subgroup such as `[Pie][Zoom]` is written with KConfigGroup, never flattened.
- **Subgroups** for keyed collections, written `[Group][Sub]` or `[Group][Sub][Key]`, for example `[Notifications][Applications][org.kde.dolphin]`. Prefer a subgroup over a key that encodes a name.
- **Keys** in CamelCase (`HideDelay`, `FavoriteApps`). Lists are KConfig string lists. Booleans are `true`/`false`.
- **Defaults live in the `.kcfg`** and are not written to the file: KConfigXT leaves a key out while it equals its default, so a later default change reaches users who never touched it.
- **A value no design document fixes** is marked PLACEHOLDER in the `.kcfg`'s `<whatsthis>` or a comment, and in the component's `docs/status.md`.
- **Moving from an older file** (`tick-tock-<component>rc`): copy it into the group once, while the group is still empty, then rename the old file to `<name>.migrated`. Never delete it.
- **Live changes:** components that follow a setting live watch `ticktockrc` with `KConfigWatcher` and write with `KConfig::Notify`.
- **Install the schema:** every component installs its `.kcfg` to `${KDE_INSTALL_KCFGDIR}`, so the shell's settings pies can read each group's keys, types, choices and defaults at run time (`docs/settings-map.md`).
- **Nothing secret** in `ticktockrc`: no tokens, passwords or account details.

## Groups

`[Layouts]` (owned by tick-tock-themes, written by its modules, read by every pie's owner): one list per static pie, `docs/pie-layouts.md`. It replaces `[Home] Slices`.

| Group | Owner | What it holds | Notes |
|---|---|---|---|
| `[Theme]` | tick-tock-themes | `Source` (`ticktock` or `plasma`), `Name` (the Tick-Tock theme: a shipped name, an installed id or a folder; empty is Ember) | Shared: every component's `ActiveTheme` follows it live (`ThemeSettings`); `TICKTOCK_THEME_SOURCE`, when set, wins over `Source` for development. |
| `[Animation]` | tick-tock-themes | `AllEffects`: the shell settings list's "All effects" speed, one of `off`, `faster`, `fast`, `standard`, `slow`, `slower`; default `standard` | Shared: every animated component and the KWin effects read it. A component's own per-effect speeds are keys in its own group, with the same values (for example `[Windows] OverviewSpeed`, `CardFlipSpeed`); a per-effect key that is absent follows `AllEffects`. **Standard is the half-speed look decided on 29 November: the active theme's durations as they are** (Ember's bloom 280 ms, close 220, flip 360; the shell settings list as written), and speed stays configurable (maintainer, 2026-12-01: "keep today's feel"). The other steps scale the theme's durations: off instant, faster 0.5x, fast 0.75x, standard 1x, slow 1.5x, slower 2x (the settings list's steps; the list calls the steps and names "a first guess"). |
| `[Sound]` | tick-tock-themes | `ThemeSounds` (`theme` or `none`), `FeedbackVolume` (Feedback volume) and `AmbianceVolume` (Ambiance volume, read by the Table through `ThemeSettings.ambianceVolume`; 0 to 1, default 1), and one level per feedback event, `<Event>Level` (`OpenLevel`, `AimLevel`, `SelectLevel`, `BackLevel`, `CancelLevel`, `SubmenuLevel`, `TickLevel`, `DetentLevel`, `NotchLevel`, `FlipLevel`, `FlipOffLevel`, `NotificationArriveLevel`; 0 to 1, default 1) | Shared. Schema: `src/renderer/settings/ticktock-themes.kcfg` (installed to the kcfg folder). Levels are guesses (PLACEHOLDER, shell settings list). Plain keys, not a subgroup: KConfigLoader, which reads schemas at run time, has no subgroups. |
| `[Pie]` | tick-tock-pie-engine | The pie's zoom (`[Pie][Zoom]`); its per-effect speeds `OpeningSpeed`, `ClosingSpeed`, `AimHighlightSpeed`, `HubLabelSpeed`, `SwapSpeed`, `SubmenuSpeed`, `ZoomSpeed` (values as `[Animation] AllEffects`; absent or unknown follows it; `ZoomSpeed` also covers the form morph) | Declared in `ticktock-pie.kcfg`. The engine passes the effective factors to looks (`motionScale`, `speed`), so a look never reads `ticktockrc` itself. |
| `[Windows]` | tick-tock-windows | Its per-effect speeds, for example `OverviewSpeed`, `CardFlipSpeed` (values as `[Animation] AllEffects`) | |
| `[Controls]` | tick-tock-controls | `ControlsSpeed` (values as `[Animation] AllEffects`; absent follows it) | Reel and dial momentum is not scaled (it follows the hand). |
| `[Input]` | tick-tock-input | Input settings | |
| `[ContextMenus]` | tick-tock-context-pies | `Style` (`pie` or `list`), `ListApps` (desktop ids that keep list menus) | Decision 45 ("Classic list"). |
| `[Home]` | tick-tock-home-search | `FavoriteApps` (desktop ids); `[Home][TakenShortcuts][<component> \| <action>]` with `Action` and `Removed`: the Meta and Meta+T takeover record | Moved from `tick-tock-homerc` (renamed `.migrated`). |
| `[Notifications]` | tick-tock-notifications | `HideDelay` (seconds, 3 to 60, or `until-dismissed`), `DoNotDisturb`; `[Notifications][Applications][<app id>]` with `HideDelay` and `Mute` | Moved from `tick-tock-notificationsrc`. |
| `[Table]` | tick-tock-table | `WallpaperPerDesktop` (the settings list's "Wallpaper scope", default `false`) | The Table's internal state stays in its applet config. |
| `[Timepiece]` | tick-tock-timepiece | `Placement` (default `bottom-center`), `Face` (default `classic`), `AlwaysShow` (default `volume`), `MoveModifier` (`meta` or `alt`, default `meta`); `[Timepiece][TrayApps][<app key>]` with `Visibility` (`always`, `attention` or `never`), `FullScreen`, `Screens` (output names) and `Schedule` | Moved from `ticktock-timepiecerc` (renamed `.migrated`). Its pie zooms stay in `[Pie][Zoom]`. |
| `[Session]` | tick-tock-shell | The session's apply-once markers, for example that the Ember global theme and sound theme were applied on the first login | Never re-applied over a theme the user picked later. |

### Per-effect speeds

Each component names its own per-effect speed keys in its own group, `<Effect>Speed`, after the effects in the shell settings list's "Animation speed" table (pie opening and closing, aim highlight, hub label, home and context swap, child rings and node chains, pie zoom, controls, video pie peek, the Timepiece, notifications, the recall list, the widget overlay, the window overview, the Alt+Tab card flip, window tiling, the virtual desktop switch, the wallpaper change, XR clusters). A theme sets how an effect moves; the speed only scales its duration. Movement that follows the hand directly has no speed.
