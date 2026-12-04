# Settings map: every settings-list item and where it is reached

The checklist for release 1 plan task 6.3 and its exit check 6.4 ("every settings item is reachable"). One row per item of the shell settings list (tick-tock-shell `docs/design/shell-settings.md`, "SL"): who owns it, the path that reaches it today, its `ticktockrc` key (`docs/settings-conventions.md`) and its state. Kept by tick-tock-themes; the plan for the missing ones is in this project's `docs/status.md`.

**States:** **Built**: reachable now. **Missing**: no path yet, to build. **Disabled**: the slice exists but is dimmed. **By design**: not a setting in release 1 (fixed, automatic or always on). **Not release 1**: a platform or pie that comes later (XR, watch, TV, the video pie). **Waits**: on a decision. Items the SL marks *Proposed* are not listed: they are not decided.

Paths: **Home** is the home pie, **Tray** the Timepiece's Tray pie, **Status** its status pie, **Table** the Table pie. **System Settings → Tick-Tock** is where every Tick-Tock setting lives (maintainer, 2026-12-02: modules in KDE's System Settings, reusing KDE's own where they cover a setting, with the pies as shortcuts). Its modules: **Look and Sound** (built), **Pies**, **Input** and **Accessibility** (planned), and links to the Timepiece's, Notifications' and the Table's pages. "Shell → …" below is planned. Home → Settings → Shell will open the Tick-Tock category.

**Exceptions** (stay outside System Settings): editing the home pie's slices in place (edit mode: aim at a slice to Move, Replace or Remove it, at a gap to Add one; Undo in the hub; a placeholder accepted 2026-12-02); moving and ordering the Timepiece in place; the pie size gesture; the quick settings toggles; per-widget settings (Plasma's own dialog); the video pie's choices.

## Pies and navigation

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| Home pie slices (rearrange, replace, add) | tick-tock-home-search, tick-tock-themes (the model) | The home pie's edit mode (an exception: in place); System Settings → Tick-Tock → Pies edits it | `[Home] Slices` | Missing (the shape is `docs/pie-layouts.md`; the editor and the owners' support are being built) |
| Context menu style (pie or classic list) | tick-tock-context-pies | System Settings → Tick-Tock → Pies (once context pies installs its `.kcfg`); Shift with a right-click shows the list once (rule 2.43) | `[ContextMenus] Style` | Built (shown when installed) |
| Classic list scope (per app or system-wide) | tick-tock-context-pies | System Settings → Tick-Tock → Pies (the apps list, picked from the installed apps) | `[ContextMenus] ListApps`, `Style` | Built (shown when installed) |
| Pie size (zoom) | tick-tock-pie-engine | Any open pie: Ctrl and scroll, pinch, controller triggers; remembered per pie. System Settings → Tick-Tock → Pies forgets the remembered sizes | `[Pie][Zoom]` | Built |
| Typing in a pie (system index search) | tick-tock-home-search, tick-tock-context-pies | System Settings → Tick-Tock → Pies | `[Home] TypeToSearch` | Built |
| Quick-selects (shown outside the rim) | tick-tock-pie-engine | Assigned per slice | none | By design (remapping is Proposed) |
| Watch entry | | | | Not release 1 |
| Pie mode per device | tick-tock-input | The approved matrix | none | By design ("design defaults, not user settings yet") |

## Input

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| Gaze dwell (XR) | | | | Not release 1 |
| Widget overlay summon (each summon on or off) | tick-tock-table | System Settings → Tick-Tock → The Table | `[Table] OverlaySummonPieSlice`, `OverlaySummonKey`, `OverlaySummonGesture` | Built |
| Overlay scope (tap: this screen; hold: every screen) | tick-tock-table | Both always available | none | By design |
| Pie size input (each zoom input on or off) | tick-tock-input | System Settings → Tick-Tock → Pies | `[Input] ZoomWheel`, `ZoomPinch`, `ZoomKeys` (`ZoomTriggers` is release 2) | Built |

## Looks

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| Theme | tick-tock-themes | System Settings → Global Theme (Ember among the installed global themes); System Settings → Tick-Tock → Look and Sound: which theme the pies follow | `[Theme] Source` (and Plasma's global theme, decision 14) | Built |
| Theme packs (install) | tick-tock-themes | | | Waits (the IceTheme receiver, decision 14) |
| Clock face | tick-tock-timepiece | Tray → Clock face; System Settings → Tick-Tock → The Timepiece | `[Timepiece] Face` | Built |
| Wallpaper | tick-tock-table | Table → Wallpaper (Next, Choose…, Dial, Slideshow) | Plasma's wallpaper config | Built |
| Wallpaper scope | tick-tock-table | Table → Settings (the Table's page); System Settings → Tick-Tock → The Table | `[Table] WallpaperPerDesktop` | Built |

### Animation speed

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| All effects | tick-tock-themes | System Settings → Tick-Tock → Look and Sound | `[Animation] AllEffects` | Built |
| Pie opening, closing, aim highlight, hub label, home and context swap, child rings and node chains, pie zoom | tick-tock-pie-engine | System Settings → Tick-Tock → Look and Sound | `[Pie] OpeningSpeed`, `ClosingSpeed`, `AimHighlightSpeed`, `HubLabelSpeed`, `SwapSpeed`, `SubmenuSpeed`, `ZoomSpeed` | Built |
| Controls | tick-tock-controls | System Settings → Tick-Tock → Look and Sound (once the owner installs its `.kcfg`) | `[Controls] ControlsSpeed` | Built (shown when installed) |
| The Timepiece | tick-tock-timepiece | System Settings → Tick-Tock → Look and Sound (once the owner installs its `.kcfg`) | `[Timepiece] TimepieceSpeed` | Built (shown when installed) |
| Window overview, Alt+Tab card flip | tick-tock-windows | System Settings → Tick-Tock → Look and Sound (once the owner installs its `.kcfg`) | `[Windows] OverviewSpeed`, `CardFlipSpeed` | Built (shown when installed) |
| Notifications, recall list | tick-tock-notifications | System Settings → Tick-Tock → Look and Sound | `[Notifications] NotificationSpeed`, `RecallSpeed` | Built |
| Widget overlay, wallpaper change | tick-tock-table | the same | none yet | Missing |
| Window tiling, virtual desktop switch | KWin | System Settings → Animations (Plasma's animation speed), linked from Look and Sound | KWin's own (`kdeglobals` `AnimationDurationFactor`) | By design: KWin's own animations |
| Video pie peek, XR clusters | | | | Not release 1 |

### Sound

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| Theme sounds (the pack's sound layer, or None) | tick-tock-themes | System Settings → Tick-Tock → Look and Sound; the sound theme in System Settings → System Sounds | `[Sound] ThemeSounds` | Built |
| Feedback volume | tick-tock-themes | System Settings → Tick-Tock → Look and Sound | `[Sound] FeedbackVolume` | Built |
| Ambiance volume | tick-tock-themes | System Settings → Tick-Tock → Look and Sound | `[Sound] AmbianceVolume` | Built |
| Per-sound levels | tick-tock-themes | System Settings → Tick-Tock → Look and Sound | `[Sound] <Event>Level` | Built |

## The Timepiece, notifications, the Table and windows

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| Timepiece placement | tick-tock-timepiece | Tray → Move; dragging (an exception: in place); System Settings → Tick-Tock → The Timepiece, with the drag modifier | `[Timepiece] Placement`, `MoveModifier` | Built |
| Always-shown icons | tick-tock-timepiece | Tray → Always show (flip slices); System Settings → Tick-Tock → The Timepiece (the status glyphs) | `[Timepiece] AlwaysShow` | Built |
| Tray app visibility | tick-tock-timepiece | Tray → Configure… | `[Timepiece][TrayApps][<app>]` | Built (the window) |
| Icon order | tick-tock-timepiece | Tray → Order; System Settings → Tick-Tock → The Timepiece (status glyphs; tray apps from the Tray pie) | `[Timepiece] IconOrder` | Built |
| Timepiece size | tick-tock-timepiece | Tray → Size; System Settings → Tick-Tock → The Timepiece | `[Timepiece] Size` | Built |
| Do not disturb | tick-tock-notifications | Status → Do not disturb (flip); the recall list; System Settings → Tick-Tock → Notifications | `[Notifications] DoNotDisturb` | Built |
| Do not disturb hours | tick-tock-notifications | System Settings → Tick-Tock → Notifications; Tray → Notifications | `[Notifications] DoNotDisturbHours` | Built |
| Notification hide delay (all, and per app) | tick-tock-notifications | System Settings → Tick-Tock → Notifications (for all, and per app); Tray → Notifications (disabled) | `[Notifications] HideDelay`; `[Notifications][Applications][<app>]` | Built |
| Widgets | tick-tock-table | Table → Widgets → Add widget… | Plasma's containment | Built |
| Per widget | tick-tock-table | The widget pie | Plasma's applet config | Built |
| Desktop folder card | tick-tock-table | Added on the first drop on bare wallpaper | | By design (automatic, rule 5.6) |
| Virtual desktops | tick-tock-table | Table → Desktops → New | KWin's | Built |
| Screens | tick-tock-table | Table → Screens (Mirror, Extend, Arrange, Only this) | KScreen's | Built |
| Overview grouping | tick-tock-windows | The window overview's chips: By app, Tile sets, Custom, Ungrouped | none (the choice lasts the session) | Built |

## Media, XR, watch and accessibility

| Setting | Owner | Reached from | Key | State |
|---|---|---|---|---|
| Subtitles, Audio, Picture | | The video pie | | Not release 1 (media after release 1, plan 5.4) |
| XR selection, XR pinboards, XR mode | | | | Not release 1 |
| Watch | | | | Not release 1 |
| High contrast (the Signal theme) | tick-tock-themes | Shell → Accessibility (planned) | `[Theme]` | Waits (whether Signal ships in release 1) |
| Screen readers (classic list system-wide) | tick-tock-context-pies | System Settings → Tick-Tock → Pies ("The classic list, in every app") | `[ContextMenus] Style=list` | Built (shown when installed) |
| Keyboard only | tick-tock-pie-engine, tick-tock-input | Always on | none | By design |

## For the components

- **Install your `.kcfg`** to `${KDE_INSTALL_KCFGDIR}` (as tick-tock-pie-engine and tick-tock-table do). The Shell settings pie reads each group's schema from there at run time (KConfigLoader) and writes through it. Not installed yet: tick-tock-notifications, tick-tock-context-pies, tick-tock-windows, tick-tock-home-search, tick-tock-timepiece, tick-tock-controls.
- **`[Animation] AllEffects`** is shared and owned by tick-tock-themes; its schema is themes'. Several components declare it in their own `.kcfg` to read it (as an enum or a string); keep reading it, but the settings pie writes it through themes' schema only.
- **Keys still to add** (owners): `[Home]` slice layout (home-search), typing in a pie (home-search), widget overlay summons and pie size inputs (table, input, engine), icon order, Timepiece size, Do not disturb hours (timepiece, notifications), the remaining per-effect speeds (notifications, table, windows).

## Check 6.4, run 2026-12-03

Of the release 1 items: 27 built, 5 by design, **13 not reachable yet**, so the check does not pass. Not release 1 (6 rows) is left out.
- **No key yet (owners):** typing in a pie (home-search); widget overlay summons and zoom inputs (table, input, engine); per-effect speeds for notifications and recall, widget overlay and wallpaper change, tiling and desktop switch (notifications, table, windows).
- **Dimmed in the Tray pie:** icon order, Timepiece size (timepiece), Do not disturb hours (notifications).
- **In progress:** home pie slices (docs/pie-layouts.md).
- **Waiting:** theme packs (IceTheme), Signal.
