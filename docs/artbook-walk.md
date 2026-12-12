# Artbook walk: themes (release 1 plan task 7.5), 2026-12-04

The look in Ember against the artbook's plates, and its motion against the motion brief. **Still partial:** plate colours by measurement, and motion easing and order have not been compared.

**Second pass, 2026-12-11** (plan 7.5, after the 2026-12-06 audit): the rows the audit touched are re-checked against artbook edition 5.17 and marked below; the list is now compared with its plate (p. 60), and the sound layer with rule 1.18 (new section).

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
| `mode-node` | Parent nodes and links (`--open 1,1`) | Differed: plain circles. Now: icon or letter, name, direction dot. **Fixed** (2026-12-06, values read from the plate's generator `media.js` `node()`): fill `colors.surface` at 88 %, a white hairline at 25 % (1.5), eight dots at 0.75 of the node's radius (radius 0.0875 of it, white at 45 %), the one nearest the way the chain went in the accent and larger (0.15), the initial at 0.25 and the name at 0.225 of the node's width, the name 0.12 of the width below. The node's size, which differed (the engine's placeholder was 16), is **fixed** in the pie engine: `nodeRadius` is the plate's 40/220 of the pie's radius (engine `src/core/geometry.h`, at the pinned 3d948ba). Node names are hollow and wrap (#111). |
| hubless fan and plate | Edge fan up from the bottom (`--form edge --hubless`) | Matches: arc, ticks, plate with name and line of metadata. |
| lists | The themed list (rule 2.42, plate "The classic list stays available", ed. 5.17 p. 60), against `render-state --form list` | **Matches:** one plate in the pie's glass, surface and edge (#128, #129); amber on the aimed row; a dimmed row's text dims and the plate stays (#127); a submenu's chevron at the row's right edge (it followed the label: **fixed** here). **Still differs** (each needs more than the look): no header naming the target with its tick row; separators are blank rows and a hairline sits between every row, where the plate draws rows of ticks with the section's name in amber and no hairlines; no row icons; no check boxes or radio dots for flip and radio items; no shortcuts on the right. The header and shortcut need the pie engine's list layout (a header row, a separator row's height, the shortcut in the menu model's slices): routed as one item, look and engine together. |
| colours (p. 29) | Ember's tokens | From the looks spec, value by value (`themes/ember/theme.json`); not re-measured on plates. |
| `ctl-`, `wov-`, `tile-`, other component plates | | Their threads report; see "Reported to themes". |

## Sound (rule 1.18), 2026-12-11

The audit re-voiced Ember's sounds (#103, #115), set perceptual levels (#107), a master over a volume per category (#116), a play button per sound (#123) and the gate (#101). Against the rule, clause by clause:

| Rule 1.18 says | Ember | |
|---|---|---|
| Feedback for opening, aiming, each slice and selecting | `open`, `aim`, `tick` (each slice crossed), `select`, and `submenu`, `back`, `cancel`, `flip`, `flipOff`, `detent`, `notch`, the notifications' and Timepiece's events | matches (`emberSoundsUnderEventNames`) |
| An ambiance of its own | `sounds.ambiance` (the Table's quiet bed) | matches |
| Both on by default | `ThemeSounds=theme`, every volume above zero by default | matches |
| Every sound has a visual partner | Each event is played on a state change that is drawn (bloom, aimed fill, rim flash, flip, dial detent, bead) | matches (by construction) |
| Each kind of sound its own volume; one switch turns all sound off | A volume per category under All sounds, each sound's level with its play button; the Theme sounds switch | matches (`settings_module`) |
| Silent behind fullscreen apps and in Do not disturb | `SoundGate`: Do not disturb from tick-tock-notifications, fullscreen set by a host that sees windows | matches (`theGateSilences`, `theGateFollowsTheSessionBus`); fullscreen from each host is a hand check |
| Ducks under playing media | Any MPRIS player playing ducks the shell | matches (`playingMediaDucks`); the duck level itself is a **PLACEHOLDER** (no value in the design: open point) |
| Placed in space in XR | | not in release 1 |

How the sounds sound is the maintainer's judgement (exit check row 11).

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

- **notifications:** the palette's hairline (`mid`) read much brighter than the plates: now the hub's edge. Call-button colours and the App actions glyph: **not in the plates' source** (re-read 2026-12-06: `notif-render.js`, `notif-scenes.js`, `notif-alt-scenes.js` and `icons.js` have no call buttons, and no "App actions" slice: the notification pie's slices are Reply, Open, Snooze, Copy, Mute app and Dismiss; `ICON_FOR` has `Call`, `Phone`, `Dismiss` for the Timepiece and watch). They stay **PLACEHOLDERS** in notifications until the artbook draws them; no token here.
- **Timepiece (timepiece#101):** the clock's drop shadow is now a token, `shape.clockShadow` (blur 0.22, offsetY 0.06 of the clock's size; colour `colors.shadow`): **fixed** here (PR below).
- **Timepiece:** status glyphs added from the artbook's Tray scenes (`tt-battery`, `tt-batlow`, `tt-charging`, `tt-vpn`, `tt-sun`, `tt-offline` and others). Night light and Bluetooth-off are not drawn (open point 26). Text-only fan slices clip (open point 21).
- **controls:** control views stay in tick-tock-controls; `ThemePalette` gains `danger` and `dangerLabel`.
- **pie engine:** parent nodes, the submenu chevron (rule 2.23; since 2026-12-05 beside the icon, not on the rim) and a binding loop with child rings: fixed here. `hubAimed` to be used once engine #47 is merged.
- **windows:** the overview takes only accent, label and surface from the theme; its dim, group cells, labels, mode row and screen-reader list are placeholders, since the artbook names no overview tokens. No plate comparison done there yet.

## Needs a decision or an owner

- The themed list as drawn on p. 60 (header, tick-row separators, row icons, checks and radio dots, shortcuts): the look draws them once the pie engine lays out a header and separator rows and carries shortcuts in the slices. Needs an owner pairing: pie engine and themes.
- The duck level under playing media: no value in the design.

- Tokens for the window overview (and the Table's dial and preview strip, open point 25): the artbook gives no values.
- Plate comparison for `wov-` and `tile-` is unassigned (windows is on stand-by).
