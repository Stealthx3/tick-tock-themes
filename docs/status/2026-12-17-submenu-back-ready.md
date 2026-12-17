# Back finds the parent pie ready (2026-12-17, branch `feat/submenu-back-ready`)

Round 33, decided by the maintainer: going back from a submenu to its parent pie, the parent must already be ready, with no late start and no gap where it runs its opening again. The maintainer chose "keep the first pie ready" and accepted that the design's back transition is a little slower than cutting it short.

**What happened before.** ThemedLook made every level's delegate again whenever the number of levels changed, except when a control or reel opened or closed. A submenu therefore rebuilt its parent. The parent's slices were dropped while it was a node, because their repeater's model was 0. Back then made the parent and all its slices from scratch, which delayed the first frame. The new parent ran its first opening (`open`, from opacity 0), which showed as a see-through pie fading in over the folding submenu. It never ran the regrow the looks spec sets for Back.

**Now.**

- **Levels are only added or removed at the end.** The level repeater's model follows `shown` this way, so a level's delegate lasts as long as the level. A submenu leaves its parent's delegate alone, and so does a control. A fresh pie still starts from none, because `shown` is emptied first, so all of its levels bloom.
- **A node keeps its slices.** They stay hidden while the level is a node and are left out for screen readers. `bubbles` ignores them.
- **Back plays the design's timing, out of the node.** The submenu folds (Ember's `submenuFold`, 300 ms). The parent regrows with `submenuRegrow`: a 200 ms delay, then 280 ms. These are the looks spec's `effects.submenuBloom` values: back `foldMs` 300, `parentRegrowDelayMs` 200, `parentRegrowMs` 280. They were already in the theme, but the rebuild meant they never ran in a chain.
- **The maintainer's follow-up on the PR, 2026-12-17:** "Use this animation but have it come out of a node, not just a shrinked pie".
  - Through the delay the parent is still drawn as its node: the small circle with its icon or letter, its name and its dots. The hub and the aim hand wait.
  - Then the pie blooms out of the node over 280 ms. It starts at the node's size (`nodeRadius / radius`) instead of Ember's 0.55, and the hub and the hand grow with it.
  - **The maintainer approved the node bloom and chose "Cross-fade the node".**
    - Over the regrow's first 80 ms, the node fades out: its plate, letter or icon, name and dots.
    - Meanwhile the pie, starting at the node's size, fades in with the hub. The total timing is unchanged.
    - 80 ms is a PLACEHOLDER (`crossFadeMs`, at the submenu speed). The looks spec has no value for it yet.
  - `regrowing`, `waitingToRegrow`, `fromNode`, `shownAsNode`, `nodeFade` and `pieFade` carry this. Back from a control (`restored()`) is unchanged.
- **The same applies in child-ring mode.** The parent ring is no longer made again when a submenu opens or closes.

- **Tests:** `renderer.second_theme` `backFindsTheParentReady` (Ember, node chain):
  - It opens Apps and checks that the parent's level and a slice are the same objects, with the slice hidden.
  - On Back it checks that they are still the same objects, with `submenuRegrow`, the delay at 200 ms and the regrow at 280 ms at Standard speed.
  - It watches the way back frame by frame. Through the delay it checks for the node, with no slices and no hub, and it checks that the pie starts at the node's size.
  - Early in the regrow, both the node and the pie must show at part strength at least once.
  - After the regrow, the node must be gone and the pie and hub at full strength.
  - It checks that the regrow takes at least as long as delay and regrow together.
  - It fails on main because the submenu makes the parent's level again. It passes with this change.
  - The full suite passes, 28 of 28 (Plasma-free build, Ubuntu image). `second_theme` also passes on Qt 6.8 (Debian image).
- **Pictures:** with the integration session. They show frames of the way back before and after the change (`TICKTOCK_THEMES_SNAPSHOT_DIR`).

## Open points

- The parent's hidden slices keep their bindings while it is a node, so every change in the submenu also updates them. This is the cost of keeping the pie ready. It is not measured here; the smoothness harness would show it.
- The links between nodes are still made again on every change of depth, so on Back the remaining link draws on again. The motion studies want the links to retract toward the node. That is not part of this change.
- The engine's PlaceholderLook (tick-tock-pie-engine) already keeps its levels, but it drops a node's slices and plays no regrow on Back in a chain. It is not the look anyone sees, so it was left alone.
