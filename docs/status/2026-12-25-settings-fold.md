# Settings into Plasma's categories, phase 1: docs (2026-12-25, branch `docs/settings-fold`)

The maintainer asked (2026-12-23) to drop the Tick-Tock category and fold its pages into Plasma's own System Settings categories, and answered the plan's ten decisions on 2026-12-25. This is phase 1 of that plan: the documents only. Nothing moves yet.

## Done

- `docs/settings-map.md`: a **Moves to (category id)** column on every table, and a paragraph naming the six destination pages (Pies, Timepiece and Table in `workspace`; Pie animations in `appearance`; Tick-Tock sounds in `themes`; Pie input in `input-devices`; Tick-Tock notifications in `applications`). "Reached from" still shows today's paths; phase 4 rewrites it page by page.
- `docs/settings-conventions.md`: three new rules. A setting Plasma has belongs to Plasma (animation speed, hide delay, Do not disturb, per-app popups; read through Plasma's classes, old key honoured for one release, one-time copy). Every module names a Plasma category and is hidden outside the session (`KCModuleData::isRelevant()` on `TICKTOCK_SESSION=1`). Every module lists all four form factors. The `[Animation]` and `[Notifications]` rows are marked as moving.

## Next

Phase 2: the five modules get `KCModuleData` with `isRelevant()` and the four form factors, still in the `ticktock` category.

## Open points

- `scripts/settings-tally.mjs` reports the "Feedback volume" row's state, "Read only", as unknown, as it did on `main` before this change.

## Interface needs

None.
