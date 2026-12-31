# Settings map: every settings-list item and where it is reached

The checklist for release 1 plan task 6.3 and its exit check 6.4 ("every settings item is reachable"). One row per item of the shell settings list (tick-tock-shell `docs/design/shell-settings.md`, "SL"): who owns it, the path that reaches it today, its `ticktockrc` key (`docs/settings-conventions.md`) and its state. Kept by tick-tock-themes; the plan for the missing ones is in this project's `docs/status.md`.

**States:** **Built**: reachable now. **Missing**: no path yet, to build. **Disabled**: the slice exists but is dimmed. **By design**: not a setting in release 1 (fixed, automatic or always on). **Not release 1**: a platform or pie that comes later (XR, watch, TV, the video pie). **Waits**: on a decision. Items the SL marks *Proposed* are not listed: they are not decided.

Paths: **Home** is the home pie, **Timepiece** the Timepiece pie (named the Tray pie until 2026-12-04), **Status** its status pie, **Table** the Table pie. **System Settings → Tick-Tock** is where every Tick-Tock setting lives (maintainer, 2026-12-02: modules in KDE's System Settings, reusing KDE's own where they cover a setting, with the pies as shortcuts; again since 2026-12-31, see below). "Shell → …" below is planned.

**One Tick-Tock section (maintainer, 2026-12-31).** Every page that holds only Tick-Tock's settings is in System Settings' own **Tick-Tock** section (category id `ticktock`, `src/host/categories/settings-ticktock.desktop`), the last group in the side list. That ends the move into Plasma's categories of 2026-12-25, which spread the pages out; the rest of that plan stays. The pages, in this order (`X-KDE-Weight`):

| Page | Plugin id | Weight |
|---|---|---|
| Pies | `kcm_ticktock_pies` | 10 |
| Timepiece (with the Tray Apps sub-page) | `kcm_ticktock_timepiece` | 20 |
| Table | `kcm_ticktock_table` | 30 |
| Tick-Tock Notifications (Do not disturb hours, per-app hide delay) | `kcm_ticktock_notifications` | 40 |
| Pie Input | `kcm_ticktock_input` | 50 |
| Pie Animations | `kcm_ticktock_look` | 60 |
| Tick-Tock Sounds | `kcm_ticktock_sounds` | 70 |

The **Page (category id)** column names each setting's page and the category it is in (`X-KDE-System-Settings-Parent-Category`). "—" means the item is not a System Settings page.

**Shared with Plasma, so on Plasma's pages** (2026-12-25, answer 2): the global animation speed (Animations), the notification hide delay for every app, Do not disturb and per-app popups (Notifications), the theme, colors and icons (Global Theme, Colors, Icons), the sound theme (System Sounds) and the overlay's key (Shortcuts). Every Tick-Tock page is hidden outside the Tick-Tock session, and the empty section with them; search and "Show Inapplicable Pages" still find them (answer 6).

**Exceptions** (stay outside System Settings): moving and ordering the Timepiece in place; the pie size gesture; the quick settings toggles; per-widget settings (Plasma's own dialog); the video pie's choices.

## Pies and navigation

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| Home pie slices (rearrange, replace, add) | tick-tock-home-search (the pie), tick-tock-themes (the editor) | System Settings → Tick-Tock → Pies, with a live preview | `[Layouts] home` | Tick-Tock → Pies (`ticktock`) | Built |
| Context menu style (pie or classic list) | tick-tock-context-pies | System Settings → Tick-Tock → Pies (once context pies installs its `.kcfg`); Shift with a right-click shows the list once (rule 2.43) | `[ContextMenus] Style` | Tick-Tock → Pies (`ticktock`) | Built (shown when installed) |
| Forget a context pie's slot positions (never, after N openings, after N days) | tick-tock-context-pies | System Settings → Tick-Tock → Pies | `[ContextMenus] ForgetSlices`, `ForgetAfterOpenings`, `ForgetAfterDays` | Tick-Tock → Pies (`ticktock`) | Built (F-09) |
| Classic list scope (per app or system-wide) | tick-tock-context-pies | System Settings → Tick-Tock → Pies (the apps list, picked from the installed apps) | `[ContextMenus] ListApps`, `Style` | Tick-Tock → Pies (`ticktock`) | Built (shown when installed) |
| Pie size (zoom) | tick-tock-pie-engine | Any open pie: Ctrl and scroll, pinch, controller triggers; remembered per pie. System Settings → Tick-Tock → Pies forgets the remembered sizes | `[Pie][Zoom]` | Tick-Tock → Pies (`ticktock`): forget sizes; the gesture stays in place | Built |
| Typing in a pie (system index search) | tick-tock-home-search, tick-tock-context-pies | System Settings → Tick-Tock → Pies | `[Home] TypeToSearch` | Tick-Tock → Pies (`ticktock`), linking Search (`search`) | Built |
| Quick-selects (shown outside the rim) | tick-tock-pie-engine | Assigned per slice | none | — | By design (remapping is Proposed) |
| Watch entry | | | | — | Not release 1 |
| Pie mode per device | tick-tock-input | The approved matrix | none | — | By design ("design defaults, not user settings yet") |

## Input

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| Gaze dwell (XR) | | | | — | Not release 1 |
| Widget overlay summon (each summon on or off) | tick-tock-table | System Settings → Tick-Tock → Pie Input (the slice, the gesture); System Settings → Shortcuts, Meta+Space (the key: unbound is off; Table and Pie Input link there) | `[Table] OverlaySummonPieSlice`, `OverlaySummonKey`, `OverlaySummonGesture` | Key: Plasma's Shortcuts (`keyboard`, Meta+Space unbound is off). Slice and gesture: Tick-Tock → Pie Input (`ticktock`) | Built |
| Overlay scope (tap: this screen; hold: every screen) | tick-tock-table | Both always available | none | — | By design |
| Pie size input (each zoom input on or off) | tick-tock-input | System Settings → Tick-Tock → Pie Input | `[Input] ZoomWheel`, `ZoomPinch`, `ZoomKeys` (`ZoomTriggers` is release 2) | Tick-Tock → Pie Input (`ticktock`) | Built |

## Looks

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| Theme | tick-tock-themes | System Settings → Global Theme (Ember among the installed global themes); the pies follow the Plasma Style ("Pies follow" dropped 2026-12-25; `[Theme] Source` stays for development) | `[Theme] Source` (and Plasma's global theme, decision 14) | Global Theme and Plasma Style (`themes`); "Pies follow" is dropped, `[Theme] Source` stays for development (answer 3) | Built |
| App colors from the Tick-Tock theme | tick-tock-themes | System Settings → Global Theme (Ember's defaults set the color scheme); Colors | `[Theme] AppColors` (on by default; applied when the person picks the theme, never at login; docs/theme-format.md, "appearance") | Colors (`themes`); the global theme sets them | Built |
| App icons from the Tick-Tock theme | tick-tock-themes | System Settings → Global Theme and Icons (no Tick-Tock row since 2026-12-25; `[Theme] AppIcons` stays at its default) | `[Theme] AppIcons` (on by default; docs/app-icons.md) | Icons (`themes`); the global theme sets them | Built |
| Theme packs (install) | tick-tock-themes | | | — | Not release 1 (decided: theme packs wait for IceTheme; release 1 has Ember and any installed Plasma global theme) |
| Clock face | tick-tock-timepiece | Timepiece → Clock face; System Settings → Tick-Tock → Timepiece | `[Timepiece] Face` | Tick-Tock → Timepiece (`ticktock`) | Built |
| Wallpaper | tick-tock-table | Table → Wallpaper (Next, Choose…, Dial, Slideshow) | Plasma's wallpaper config | — (Plasma's) | Built |
| Wallpaper scope | tick-tock-table | Table → Settings (the Table's page); System Settings → Tick-Tock → Table | `[Table] WallpaperPerDesktop` | Tick-Tock → Table (`ticktock`); the containment dialog's repeat is dropped | Built |
| One shared Table card | tick-tock-table | System Settings → Tick-Tock → Table | `[Table] TableCardShared` | Tick-Tock → Table (`ticktock`) | Built (C-01) |

### Animation speed

Every speed offers Disabled, 0.5×, 1×, 1.5× and 2× (maintainer, 2026-12-16; the stored names are in `settings-conventions.md`). A single effect's speed also offers Same as all effects.

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| All effects | tick-tock-themes | System Settings → Appearance & Style → Animations (Plasma's global speed; linked from Pie Animations) | `[Animation] AllEffects` | Plasma's Animations → Global animation speed (`appearance`, kdeglobals `AnimationDurationFactor`), shared with the Plasma session (answer 2) | Built |
| Pie opening, closing, aim highlight, hub label, home and context swap, child rings and node chains, pie zoom | tick-tock-pie-engine | System Settings → Tick-Tock → Pie Animations | `[Pie] OpeningSpeed`, `ClosingSpeed`, `AimHighlightSpeed`, `HubLabelSpeed`, `SwapSpeed`, `SubmenuSpeed`, `ZoomSpeed` | Tick-Tock → Pie Animations (`ticktock`) | Built |
| Controls | tick-tock-controls | System Settings → Tick-Tock → Pie Animations (once the owner installs its `.kcfg`) | `[Controls] ControlsSpeed` | Tick-Tock → Pie Animations (`ticktock`) | Built (shown when installed) |
| The Timepiece | tick-tock-timepiece | System Settings → Tick-Tock → Pie Animations (once the owner installs its `.kcfg`) | `[Timepiece] TimepieceSpeed` | Tick-Tock → Pie Animations (`ticktock`) | Built (shown when installed) |
| Window overview, Alt+Tab card flip | tick-tock-windows | System Settings → Tick-Tock → Pie Animations (once the owner installs its `.kcfg`) | `[Windows] OverviewSpeed`, `CardFlipSpeed` | Tick-Tock → Pie Animations (`ticktock`) | Built (shown when installed) |
| Notifications, recall list | tick-tock-notifications | System Settings → Tick-Tock → Pie Animations | `[Notifications] NotificationSpeed`, `RecallSpeed` | Tick-Tock → Pie Animations (`ticktock`) | Built |
| Widget overlay, wallpaper change | tick-tock-table | System Settings → Tick-Tock → Pie Animations | `[Table] WidgetOverlaySpeed`, `WallpaperChangeSpeed` | Tick-Tock → Pie Animations (`ticktock`) | Built |
| Window tiling, virtual desktop switch | KWin | System Settings → Animations (Plasma's animation speed), linked from Pie Animations | KWin's own (`kdeglobals` `AnimationDurationFactor`) | Plasma's Animations (`appearance`) | By design: KWin's own animations |
| Video pie peek, XR clusters | | | | — | Not release 1 |

### Sound

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| Theme sounds (the pack's sound layer, or None) | tick-tock-themes | System Settings → Tick-Tock → Tick-Tock Sounds; the sound theme in System Settings → System Sounds | `[Sound] ThemeSounds` | Tick-Tock → Tick-Tock Sounds (`ticktock`); the sound theme: System Sounds (`themes`) | Built |
| All sounds | tick-tock-themes | System Settings → Tick-Tock → Tick-Tock Sounds | `[Sound] AllSounds` | Tick-Tock → Tick-Tock Sounds (`ticktock`) | Built (maintainer, 2026-12-08) |
| Pies, Controls, Notifications, The Timepiece volumes | tick-tock-themes | System Settings → Tick-Tock → Tick-Tock Sounds | `[Sound] PiesVolume`, `ControlsVolume`, `NotificationsVolume`, `TimepieceVolume` | Tick-Tock → Tick-Tock Sounds (`ticktock`) | Built (maintainer, 2026-12-08) |
| Feedback volume (before the categories) | tick-tock-themes | not shown | `[Sound] FeedbackVolume` | — | Read only |
| Ambiance volume | tick-tock-themes | System Settings → Tick-Tock → Tick-Tock Sounds | `[Sound] AmbianceVolume` | Tick-Tock → Tick-Tock Sounds (`ticktock`) | Built |
| Aim and step ticks (their level) | tick-tock-themes | System Settings → Tick-Tock → Tick-Tock Sounds | `[Sound] TickLevel` | Tick-Tock → Tick-Tock Sounds (`ticktock`) | Built |
| Per-sound levels | tick-tock-themes | System Settings → Tick-Tock → Tick-Tock Sounds | `[Sound] <Event>Level` | Tick-Tock → Tick-Tock Sounds (`ticktock`) | Built |

## The Timepiece, notifications, the Table and windows

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| Timepiece placement | tick-tock-timepiece | Timepiece → Move; dragging (an exception: in place); System Settings → Tick-Tock → Timepiece, with the drag modifier (read when the Timepiece starts, so a change waits for a restart) | `[Timepiece] Placement`, `MoveModifier` | Tick-Tock → Timepiece (`ticktock`) | Built |
| Always-shown icons | tick-tock-timepiece | Timepiece → Always show (flip slices); System Settings → Tick-Tock → Timepiece (the status glyphs) | `[Timepiece] AlwaysShow` | Tick-Tock → Timepiece (`ticktock`) | Built |
| Tray app visibility | tick-tock-timepiece | System Settings → Tick-Tock → Timepiece → Tray Apps (a sub-page; Timepiece → Configure… opens it) | `[Timepiece][TrayApps][<app>]` | Tick-Tock → Timepiece → Tray Apps, a sub-page (`ticktock`, answer 8); Configure… opens it | Built (the sub-page) |
| Icon order | tick-tock-timepiece | Timepiece → Order; System Settings → Tick-Tock → Timepiece (status glyphs; tray apps from the Timepiece pie) | `[Timepiece] IconOrder` | Tick-Tock → Timepiece (`ticktock`) | Built |
| Timepiece size | tick-tock-timepiece | Timepiece → Size; System Settings → Tick-Tock → Timepiece | `[Timepiece] Size` | Tick-Tock → Timepiece (`ticktock`) | Built |
| Do not disturb | tick-tock-notifications | Status → Do not disturb (flip); the recall list; System Settings → Apps & Windows → Notifications (Plasma's Do Not Disturb, shared with the Plasma session) | `[Notifications] DoNotDisturb` | Plasma's Do Not Disturb (plasmanotifyrc `[DoNotDisturb] Until`), shared with the Plasma session (answer 2) | Built |
| Do not disturb hours | tick-tock-notifications | System Settings → Tick-Tock → Tick-Tock Notifications; Timepiece → Notifications | `[Notifications] DoNotDisturbHours` | Tick-Tock → Tick-Tock Notifications (`ticktock`) | Built |
| Notification hide delay (all, and per app) | tick-tock-notifications | System Settings → Apps & Windows → Notifications, Hide after (all apps, Plasma's); System Settings → Tick-Tock → Tick-Tock Notifications (per app); Timepiece → Notifications opens that page | `[Notifications] HideDelay`; `[Notifications][Applications][<app>]` | All: Plasma's Notifications → Hide after (`applications`, plasmanotifyrc `PopupTimeout`, answer 2). Per app: Tick-Tock → Tick-Tock Notifications (`ticktock`) | Built |
| Widgets | tick-tock-table | Table → Widgets → Add widget… | Plasma's containment | — (Plasma's) | Built |
| Per widget | tick-tock-table | The widget pie | Plasma's applet config | — (Plasma's) | Built |
| Desktop folder card | tick-tock-table | Added on the first drop on bare wallpaper | | — | By design (automatic, rule 5.6) |
| Virtual desktops | tick-tock-table | Table → Desktops → New | KWin's | — (KWin's) | Built |
| Screens | tick-tock-table | Table → Screens (Mirror, Extend, Arrange, Only this) | KScreen's | — (KScreen's) | Built |
| Overview grouping | tick-tock-windows | The window overview's chips: By app, Tile sets, Custom, Ungrouped | none (the choice lasts the session) | — | Built |

## Media, XR, watch and accessibility

| Setting | Owner | Reached from | Key | Page (category id) | State |
|---|---|---|---|---|---|
| Subtitles, Audio, Picture | | The video pie | | — | Not release 1 (media after release 1, plan 5.4) |
| XR selection, XR pinboards, XR mode | | | | — | Not release 1 |
| Watch | | | | — | Not release 1 |
| High contrast (the Signal theme) | tick-tock-themes | Shell → Accessibility (planned) | `[Theme]` | A global theme (`themes`) when it comes | Not release 1 (decided: Signal waits) |
| Screen readers (classic list system-wide) | tick-tock-context-pies | System Settings → Tick-Tock → Pies ("The classic list, in every app") | `[ContextMenus] Style=list` | Tick-Tock → Pies (`ticktock`) | Built (shown when installed) |
| Keyboard only | tick-tock-pie-engine, tick-tock-input | Always on | none | — | By design |

## For the components

- **Install your `.kcfg`** to `${KDE_INSTALL_KCFGDIR}` (as tick-tock-pie-engine and tick-tock-table do). The Shell settings pie reads each group's schema from there at run time (KConfigLoader) and writes through it. Not installed yet: tick-tock-notifications, tick-tock-context-pies, tick-tock-windows, tick-tock-home-search, tick-tock-timepiece, tick-tock-controls.
- **`[Animation] AllEffects`** is shared and owned by tick-tock-themes; its schema is themes'. Several components declare it in their own `.kcfg` to read it (as an enum or a string); keep reading it, but the settings pie writes it through themes' schema only.

## Check 6.4, run 2026-12-04

Of the release 1 items: 36 built and 6 by design: **0 open**, so the check passes. Not release 1 (8 rows, with theme packs and the Signal theme: decisions file, "Themes in release 1") is left out.

How it was checked: each key against its owner's `main` (the schema, and the code that reads it) and the schemas, pie descriptors and modules installed on the test machine. The modules' own tests drive writing. **Not done:** changing every setting in a running session and watching it take effect.
