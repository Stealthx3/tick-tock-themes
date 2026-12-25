# Pie Animations, Tick-Tock Sounds and Tick-Tock Notifications (2026-12-25, branch `feat/settings-appearance`)

Phase 4, second half, of the plan to fold the Tick-Tock category into Plasma's System Settings categories (the maintainer, 2026-12-23; answers of 2026-12-25). Stacked on `feat/settings-workspace`. After it no module names the `ticktock` category; System Settings hides the empty category, and phase 6 deletes its file.

## Done

- **Pie Animations** (`kcm_ticktock_look`, Appearance & Style, weight 41, beside Animations; answer 5): each effect's own speed. "Same as all effects" is now "Same as Plasma's speed"; the All effects row and the tiling row give way to one link to Plasma's Animations. Themes' schema is no longer loaded here, so nothing writes `[Animation]`. The plugin id is kept, so links to Look and Sound land here.
- **Tick-Tock Sounds** (`kcm_ticktock_sounds`, Colors & Themes, weight 91, beside System Sounds): Look and Sound's sound section, unchanged. It loads only themes' `[Sound]` group (`keepOnly` in `TickTockSettingsModule`), so Defaults leaves `[Theme]` and `[Animation]` alone.
- **Tick-Tock Notifications** (`kcm_ticktock_notifications`, Apps & Windows, weight 21, beside Notifications; answer 4): the daily Do not disturb hours and each app's own hide delay. The hide delay for every app, Do not disturb and muting are Plasma's (answer 2; tick-tock-notifications reads them), linked from here. It loads only `DoNotDisturbHours` from the schema, so Defaults never deletes the moved keys. The plugin id is kept (the Timepiece pie and notifications link to it until phase 5 points them at Plasma's page).
- **Dropped** (answer 3; Plasma has them): "Pies follow" (`[Theme] Source` stays for development), the app colors box and the app icons box, with `appappearance.{h,cpp}` and its test. The Ember global theme sets the color scheme itself (`docs/theme-format.md`).
- Tests: `host.settings_module` (Pie Animations: only speeds, no All effects box, the Animations link), new `host.settings_sounds` (the [Sound] group only, Defaults leaves the rest, each sound plays), `host.settings_small_modules` (Tick-Tock Notifications), `host.settings_placement`.
- Docs: `settings-map.md`, `theme-format.md`, `accessibility.md`, `exit-check.md`.
- Pictures: `Planning phase/Settings-fold-2026-12-25/p4-before-*` and `p4b-after-*`.

## Next

Phase 5: the Timepiece's Tray apps sub-page; the links from the Timepiece and notifications.

## Open points

- Names in title case, as KDE's pages are: "Pie Animations", "Tick-Tock Sounds", "Tick-Tock Notifications".
- In the podman pictures some link buttons show a black icon: the container's icon theme lacks those sizes (today's page shows the same). The Animations link uses `preferences-desktop-animations`, which draws there (integration review, 2026-12-25).

## Interface needs

None.
