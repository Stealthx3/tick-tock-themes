# Pies, Timepiece and Table in Workspace; a Pie Input page (2026-12-25, branch `feat/settings-workspace`)

Phase 4, first half, of the plan to fold the Tick-Tock category into Plasma's System Settings categories (the maintainer, 2026-12-23; answers of 2026-12-25). Stacked on `feat/settings-hide` (phase 2).

## Done

- **Workspace** (`workspace`): Pies (weight 30), Timepiece (31) and Table (32), after General Behavior and Search. Plain names (answer 7): "The Timepiece" and "The Table" become "Timepiece" and "Table". Plugin ids unchanged, so `systemsettings kcm_ticktock_…` links still land.
- **Pie Input** (`kcm_ticktock_input`, Input & Output, weight 71, after Game Controller): which inputs zoom a pie (`[Input]`, from Pies) and the widget overlay's slice and gesture summons (`[Table]`, from Table). The overlay's key is Plasma's global shortcut (Meta+Space, tick-tock-table#143); Pie Input and Table link to Shortcuts.
- Pies: the zoom inputs give way to a link to Pie Input; Typing in a pie gains a link to Plasma Search. It no longer loads the input layer's schema.
- Table: the three summon rows give way to links to Shortcuts and Pie Input.
- Tests: `host.settings_pies` (no input schema), `host.settings_small_modules` (Table without the summons; Pie Input writes both owners' keys and shows every row), `host.settings_placement` (each module's exact category).
- `docs/settings-map.md` and `docs/pie-layouts.md`: the new paths.
- Pictures (before and after, for the maintainer's approval): `Planning phase/Settings-fold-2026-12-25/p4-before-*` and `p4a-after-*`.

## Next

The second half (`feat/settings-appearance`): Look and Sound becomes Pie Animations and Tick-Tock Sounds; Notifications becomes Tick-Tock Notifications.

## Open points

- KDE names its pages in title case, so the new page is "Pie Input"; the plan wrote "Pie input".

## Interface needs

None.
