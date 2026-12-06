# Artbook walk: themes (release 1 plan task 7.5), 2026-12-04

The look in Ember against the artbook's plates, and its motion against the motion brief. **Still partial:** lists, plate colours by measurement, and motion easing and order have not been compared.

## Rendering a state (for every walking thread)

`tools/render-state` (built with the tests, not installed) draws one pie state offscreen with Ember:

```sh
cmake -S . -B build -G Ninja && cmake --build build --target render-state
build/bin/render-state menu.json out.png [--form full|edge|corner] [--span-start 270] [--hubless] [--home] \
    [--rings] [--open 0,2] [--aim 3 | --aim-hub] [--zoom 2] [--size 600x600] [--at X,Y]
```

`menu.json` is an `org.ticktock.menu` document (icons `tt-<key>`). It uses its own empty settings, so it never reads or writes yours.

## Plates

| Plate | What was compared | Result |
|---|---|---|
| `hub-home` (right half) | Home pie at rest, eight icon slices | Matches: glass disc, rim ticks, hub, icons (the artbook's own, `docs/icons.md`). Our icons sit slightly larger relative to the disc. |
| `hub-home` (left half) | Pointer on the hub of a context pie: amber hub offering Home | Differed: no state at all. Fixed (the hub turns amber with the home icon). |
| aimed slice (as in `mode-ring`, `mode-node`) | Amber slice, icon with name below, hand at the hub, hub naming the slice | Matches in a ring-less pie. |
| `hub-home` danger slice | Red tint and red icon | **Matches** where it applies: `anAimedPullSliceStaysRed` (pull slices are red, aimed or not); context pies mark the slices (their thread). |
| `mode-ring` | Child ring (render-state `--rings --open 1`) | **Matches / decided** (re-checked 2026-12-06): a short arc just outside the chosen slice, parent dimmed, as the plate (maintainer, 2026-12-04, Decisions-answered-2026-12-01.md "Artbook walk answers" (1)). |
| `mode-node` | Parent nodes and links (`--open 1,1`) | Differed: plain circles. Now: icon or letter, name, direction dot. **Still differs** (not re-rendered 2026-12-06): the plate's nodes are larger (the engine's `nodeRadius`, a placeholder 16 in Decisions-answered) and carry small tick dots; both are the engine's geometry, routed, and wait on the design value. |
| hubless fan and plate | Edge fan up from the bottom (`--form edge --hubless`) | Matches: arc, ticks, plate with name and line of metadata. |
| lists | | **Still not compared** with a plate: list rows are drawn by `ThemedLook` (surface, edge, amber when aimed, danger for pull) from the looks spec; no plate for them in this walk. |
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

- **notifications:** the palette's hairline (`mid`) read much brighter than the plates: now the hub's edge. Call-button colours have no token (open point 26) and the App actions glyph differs (notifications#45): **still differs**, waiting on the `nt-` plates' values (not invented here).
- **Timepiece (timepiece#101):** the clock's drop shadow is now a token, `shape.clockShadow` (blur 0.22, offsetY 0.06 of the clock's size; colour `colors.shadow`): **fixed** here (PR below).
- **Timepiece:** status glyphs added from the artbook's Tray scenes (`tt-battery`, `tt-batlow`, `tt-charging`, `tt-vpn`, `tt-sun`, `tt-offline` and others). Night light and Bluetooth-off are not drawn (open point 26). Text-only fan slices clip (open point 21).
- **controls:** control views stay in tick-tock-controls; `ThemePalette` gains `danger` and `dangerLabel`.
- **pie engine:** parent nodes, the submenu chevron (rule 2.23; since 2026-12-05 beside the icon, not on the rim) and a binding loop with child rings: fixed here. `hubAimed` to be used once engine #47 is merged.
- **windows:** the overview takes only accent, label and surface from the theme; its dim, group cells, labels, mode row and screen-reader list are placeholders, since the artbook names no overview tokens. No plate comparison done there yet.

## Needs a decision or an owner

- Tokens for the window overview (and the Table's dial and preview strip, open point 25): the artbook gives no values.
- Plate comparison for `wov-` and `tile-` is unassigned (windows is on stand-by).
