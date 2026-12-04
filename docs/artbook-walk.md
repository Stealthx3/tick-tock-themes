# Artbook walk: themes (release 1 plan task 7.5), 2026-12-04

The look in Ember against the artbook's plates, and its motion against the motion brief. **This pass is partial:** only the rows marked compared were put side by side.

## Plates

| Plate | What was compared | Result |
|---|---|---|
| `hub-home` (right half) | Home pie at rest, eight icon slices | Matches: glass disc, rim ticks, hub, icons (the artbook's own, `docs/icons.md`). Our icons sit slightly larger relative to the disc. |
| `hub-home` (left half) | Pointer on the hub of a context pie: amber hub offering Home | Differed: no state at all. Fixed (the hub turns amber with the home icon). |
| aimed slice (as in `mode-ring`, `mode-node`) | Amber slice, icon with name below, hand at the hub, hub naming the slice | Matches in a ring-less pie. |
| `hub-home` danger slice | Red tint and red icon | Not rendered: Ember draws this on pull slices only; to check with context pies. |
| `mode-ring` | The child ring itself | Not compared. |
| `mode-node` | Parent nodes (app icon or letter, ticks), links | Not compared. |
| fans, hubless plate, lists | | Not compared. |
| colours (p. 29) | Ember's tokens | From the looks spec, value by value (`themes/ember/theme.json`); not re-measured on plates. |
| `ctl-`, `wov-`, `tile-`, other component plates | | Their threads report; see "Reported to themes". |

## Motion (motion brief's default half-speed column)

| Effect | Brief | Ember | |
|---|---|---|---|
| Bloom out of the hub | 280 ms | 280 ms | matches |
| Close | 220 ms | 220 ms | matches |
| Aimed slice fill / drain | 120 / 180 ms | 120 / 180 ms | matches |
| Rim flash on a crossing | 320 ms | 320 ms | matches |

Durations only: easing and order were taken from the looks spec and not re-checked frame by frame against `motion-studies.html`.

## Icons

The artbook's 132 line icons are Ember's (`tt-<key>`); every owner was told the names. A component shows them once its menus and pie descriptors name them.

## Reported to themes

- **windows:** the overview takes only accent, label and surface from the theme; its dim, group cells, labels, mode row and screen-reader list are placeholders, since the artbook names no overview tokens. No plate comparison done there yet.

## Needs a decision or an owner

- Tokens for the window overview (and the Table's dial and preview strip, open point 25): the artbook gives no values.
- Plate comparison for `wov-` and `tile-` is unassigned (windows is on stand-by).
