# The global animation speed is Plasma's (2026-12-25, branch `feat/plasma-animation-speed`)

Phase 3 of the plan to fold the Tick-Tock category into Plasma's System Settings categories (the maintainer, 2026-12-23; answers of 2026-12-25). Answer 2: the animation speed is shared with the plain Plasma session. No visible change.

## Done

- `src/renderer/plasmaspeed.{h,cpp}`: the all-effects factor in one order for every component: `kdeglobals` `[KDE] AnimationDurationFactor` when the key is there; else `[Animation] AllEffects` unless `[Animation] MovedToPlasma` is true; else 1. And the one-time copy: a changed `AllEffects` goes into Plasma's key when that key is absent and the step is not standard, then `MovedToPlasma=true` (both with Notify). `AllEffects` is never deleted. The marker exists because Plasma's page deletes its key when the slider returns to 1×.
- `ThemeSettings` runs the copy when it starts, reads `animationsOff` through the rule and follows `kdeglobals` live. tick-tock-themes is the only writer of Plasma's key and of the marker; the other components only read (spec: shared notes, phase 3).
- Tests: `renderer.plasma_speed` (order, copy once, never delete, Plasma's own choice kept, standard not written); `plasma.startup_splash` covers Plasma's factor 0 and the old key before the move.

## Next

- The components read the same rule (pie-engine, controls, timepiece, windows, notifications, table: one pull request each).
- Phase 4: the Look and Sound page's "All effects" row becomes a link to Plasma's Animations page. Until then, a change there after the copy has no effect, so this and phase 4 should reach users together.

## Open points

- Whether Plasma's Animations page writes its key with KConfig's Notify, so running components follow a change at once, is not checked here; a restart always picks it up.

## Interface needs

`[Animation] MovedToPlasma` (bool, written only by tick-tock-themes) joins the shared `[Animation]` group (docs/settings-conventions.md, in the phase 1 pull request).
