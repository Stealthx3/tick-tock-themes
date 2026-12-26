# The Tray settings window becomes the Timepiece page's Tray Apps sub-page (2026-12-25, branch `feat/settings-tray-apps`)

Phase 5 of the plan to fold the Tick-Tock category into Plasma's System Settings categories (the maintainer, 2026-12-23; answer 8 of 2026-12-25: the Tray settings window becomes a sub-page of the Timepiece page). Stacked on `feat/settings-appearance`. tick-tock-timepiece#212 is the other half: Configure… opens this page with `--args tray-apps`, the window goes, and the Timepiece lists its apps over D-Bus (`docs/dbus.md` there).

## Done

- `kcms/timepiece/trayapps.{h,cpp}`: the apps from the running Timepiece (`org.ticktock.Timepiece` `TrayApps()`, `Screens()` at `/Timepiece`), then apps known only from the settings kept in `ticktockrc` (all of them when the Timepiece is not running). Per app, staged and written on Apply into `[Timepiece][TrayApps][<key>]` with Notify: `Visibility`, `FullScreen`, `Screens`, `Schedule` (`Mon,Tue 09:00-17:00; Sat,Sun 10:00-12:00`; spans such as `Mon-Fri` are read too). "When" is one choice (Always, Per screen, On a schedule), as in the window: picking one removes the other key. A group left with no key goes. Defaults clears every app's settings, like the rest of the page.
- `TimepieceModule`: `trayApps` and `openTrayApps` (the argument `tray-apps` pushes the sub-page when the page opens).
- `ui/TrayApps.qml`: plate p. 98's columns and wording (App, Shows, When, In full screen; the inherited wording in the Shows box; screens as toggle buttons; time ranges with weekday buttons; Add a Time Range), in System Settings' own controls and colours.
- The Timepiece page links to it ("Tray apps: Tray Apps…").
- Test `host.settings_timepiece`: a Timepiece answer, staging, Apply into the nested groups, the schedule format both ways, a range and a schedule going, the group going, apps known only from the file, the argument opening the sub-page.

## Next

Phase 6, one release after phase 3: the `ticktock` category file goes and the moved keys are no longer read.

## Open points

- The time fields take and show 24-hour `HH:MM`. The old window showed the region's 12- or 24-hour form and stored `HH:MM`.
- The plate's amber chips and dots are drawn with System Settings' controls (checkable buttons), which take Ember's colours under the Ember style.
- The plate's four columns need about 44 grid units; in a narrower page each app takes two lines (name and In full screen, then Shows and When) and the column heads go.

## Interface needs

None beyond tick-tock-timepiece#212's D-Bus methods.
