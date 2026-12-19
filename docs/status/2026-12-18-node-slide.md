# A parent pie slides to its node's place (2026-12-18, branch `feat/node-slide`)

tick-tock-pie-engine now opens a submenu where it was clicked, inside its parent, and the parent's node makes room beside it (its `docs/decisions.md`, 2026-12-18). The parent's `x` and `y` in `levels` change with that.

- The look moves the node there over the submenu's opening time, and the link to the submenu starts from where the node is drawn. Further nodes do the same as the chain grows or shrinks.
- On Back the pie grows out of its node's place to its own, the hub and the aim hand with it.
- With an engine that leaves the node in the parent's middle nothing moves, as before.
- Easing: ease-out, at the submenu's time (PLACEHOLDER: the looks spec has no entry for it).
- **Test:** `renderer.second_theme` `theParentSlidesToItsNode`, against the engine's branch.

## Open points

None.

## Interface needs

- tick-tock-pie-engine's branch `feat/child-at-click`; either can merge first.
