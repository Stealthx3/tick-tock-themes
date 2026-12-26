# The theme format

**Shared interface, owned by tick-tock-themes.** Every component draws with the active theme, and theme packs carry it. A change to this format is opened here as a pull request and reviewed by tick-tock-shell, the integration project, before it merges (CLAUDE.md, "Shared interfaces"). The format carries a version number from its first release (plan section 4; the theme format is part of the portable spec, case study p. 63).

Format version: **3**, reviewed by tick-tock-shell (pull request 10; the `raised` token, pull request 14, and the theme sources, pull request 12, likewise). **Every themeable key is optional; what a theme leaves out is Ember's, key by key** (maintainer decision, 2026-11-30: "For themes, all themeable components should be optional, with a fallback to the ember theme, which is to be the default."). Version 3 adds no keys: versions 1 and 2 documents read unchanged, and a version 2 reader refuses a version 3 document rather than drawing it half (the history is at the end). Code: `src/core/theme.h` (the model and the reader), `src/renderer/` (loading it for QML and drawing it).

## What a theme can and cannot change

A theme changes the pie's **shape, colors, surface texture, animation and sound** (rule 1.18). It **never changes slice order or how the pie behaves** (rule 1.19): not the order or direction of slices, not what a slice does, not how the pie is summoned, aimed and confirmed, not what the hub does (artbook p. 27). Every opening ends on the same layout, so a practiced stroke lands on the same slice in any theme (artbook p. 28).

The format keeps this by construction, in three layers:

1. **Nothing to say it with.** The format has no key for a slice, an order, a direction, a size that hit testing uses, an action, an input, a shortcut or code. Sizes in a theme are drawing sizes inside the band the engine lays out (gaps, rounding, line widths); the hub's radius, the rim, the ring width, the commit distance and zoom limits belong to the engine (tick-tock-pie-engine, `geometry.h`).
2. **Refused, not ignored.** A document that carries a key that reaches into order or behavior, at any depth, is refused whole: `action`, `actions`, `angle`, `angles`, `bindings`, `code`, `commitDistance`, `commitDistanceMm`, `direction`, `directions`, `enabled`, `hitTest`, `hubRadius`, `input`, `items`, `keys`, `layout`, `maxSlices`, `menu`, `metrics`, `mode`, `order`, `qml`, `radius`, `ringWidth`, `script`, `scripts`, `shortcut`, `shortcuts`, `slices`, `spanStart`, `targets`, `zoomLimits`, `zoomStep`. Refusing them means no later reader can be tempted to honor them.
3. **No route to the engine.** The renderer draws a theme as a *look* for the engine's `PieView` (tick-tock-pie-engine, `docs/looks.md`). A look reads what the engine laid out and never calls its intents, so even a bug in a look cannot move a slice or change what it does. The second-theme test checks the result: the same strokes choose the same items in Ember and in Petal (`tests/second_theme_test.cpp`).

Themes are **data and assets only**; nothing in a theme runs (the decision log's "Packs cannot run code" is still open; version 1 takes the safe side, see Open points).

## A theme on disk

A theme is a folder:

```
org.example.mytheme/
  theme.json          the document below
  sounds/*.wav        feedback sounds and the ambiance (WAV only)
  textures/*.png      surface textures (.png, .jpg, .jpeg, .webp or .svg)
```

An installed theme lives in `$XDG_DATA_DIRS/tick-tock/themes/<id>/` and is found by its id; only a real id (`isThemeId`: reverse-DNS, no `/`) is looked up there, so a theme source cannot reach a `theme.json` outside that folder. Every file a document names is a relative path inside its folder: no `..`, no leading `/`, no `\`, no `:` (so no URLs or drive letters), no empty segments. A **theme pack** carries one theme in a single file (artbook p. 30); how that file is packed (an archive of this folder, presumably) is an open point.

Where themes are found: the shipped ones are compiled into the QML module (release 1 ships `ember` only; Petal is a test theme in `themes/petal`, loaded by folder and not installed); installed ones in `$XDG_DATA_DIRS/tick-tock/themes/<id>/theme.json`; or any folder by path.

## Ember is the default, and fills every gap (version 3)

Ember, the default theme, is complete: it gives every key below a value, and it is compiled into the reader (`themes/ember/theme.json`; `defaultTheme()` in `src/core/theme.h`). A version 3 document is laid over Ember **key by key, not section by section**:

- **Anything a theme leaves out is Ember's**: a whole section, one effect, one key of an effect, one color, one sound event, one key of a sound. A theme that sets only `animation.open.duration` keeps Ember's curve and starting scale for the opening; one that sets only `sounds.feedback.aim.volume` keeps Ember's aim sound at that volume.
- **A malformed value is Ember's**, with a warning naming the key (`colors.accent: must be a color ...; Ember's value used`). That covers a wrong type, a value out of range, an unknown curve or enum value, a bad color and an unsafe path. Where two keys break a rule together (a band's `to` below its `from`), the object holding them is taken from Ember. A key Ember does not have (`colors.fills`, `shape.outline`) is dropped instead.
- **Files the theme leaves out are Ember's files**, played or drawn from Ember's folder; a theme's own files are inside its own folder as always.
- **Still refused whole**: a key that reaches into order or behavior (at any depth), a newer `version`, a missing or bad `format`, `id` or `name`, and anything that is not a JSON object. Unknown keys still only warn. `author`, `themeVersion`, `license` and `description` are optional and are never taken from Ember (they describe the theme, not its look).
- **The active theme falls back too**: `ActiveTheme` with no source, a source that does not load or one that is refused is Ember (`ActiveTheme.loaded.errorString` says why).

A whole theme can be one key. This is Ember with a blue accent:

```json
{
  "format": "org.ticktock.theme",
  "version": 3,
  "id": "org.example.blue-ember",
  "name": "Blue Ember",
  "colors": { "accent": "#3fa9ff" }
}
```

Versions 1 and 2 keep their rules: their documents must be complete, and a malformed value refuses them (below). The tables below give each key's version 1 and 2 status; in version 3 none is required.

## The window overview (optional section)

`overview`, read from version 2 documents on; a version 3 theme gets what it leaves out from Ember. Older readers warn and ignore it. Text, muted text, accent and the label on accent are `colors.label`, `labelMuted`, `accent`, `accentLabel`.

| Key | Is | Ember |
|---|---|---|
| `dim` | over the desktop | #0e1118 |
| `card`, `cardBar`, `cardBorder` | a group's card, its bar and edge | #1c2029, #232834, white 8% |
| `glow` | around the aimed card | accent 22% |
| `chip` | a mode chip at rest | white 10% |
| `badges` | 1 to 32 group badge colors, repeating | six |
| `handBadge` | the badge of a group the person made; a glyph in `dim` (`colors.surface` without one) is drawn on it | #c79bff (PLACEHOLDER) |
| `cardRadius`, `glowRadius`, `dropFrameRadius` | logical pixels, 0 to 64 | 10, 14, 16 |

`handBadge` (2026-12-15, for tick-tock-windows) is optional: a component keeps a color of its own where a theme has none, and always in the `plasma` source. It is never the only sign of such a group: the badge has its own glyph, two windows one on the other. Ember's is the approved overview mockup's purple, Petal's a deeper violet that reads on its light surface (#8b5a9e); both are PLACEHOLDERS until the artbook draws the badge. Ember's fourth `badges` color is the same purple, from the plates, so there the glyph alone tells the two apart. A theme's `handBadge` should have at least 4.5:1 against the glyph and 3:1 against `card`.

Ember's other values were measured on the `wov` plates by tick-tock-windows (maintainer decision 2026-12-04; not in the looks spec). In QML: `ActiveTheme.theme.overview`, empty when the theme has none. In the `plasma` source it is Ember's (or the Plasma style's extras'): a component there should keep Plasma's colors.

## Theme sources: Tick-Tock, Plasma, and later IceTheme

**Decided (maintainer, 2026-11-30):** "we should set aside the ability to use plasma themes specifically within tick-tock. Eventually, the tick-tock specific theme system will become an IceTheme receiver, but the user should be able to toggle the use of either."

The **ThemeSource** setting (`ActiveTheme.themeSource`) picks where the active theme comes from. Every source yields a theme document that is laid over Ember like a version 3 theme, so a source only says what it knows:

| `ThemeSource` | The active theme | Status |
|---|---|---|
| `ticktock` (default) | Tick-Tock's own themes: the theme `ActiveTheme.source` names (a shipped name, an installed id or a folder), else Ember. | Built. |
| `plasma` | The active Plasma style (decisions 13, 14 and 16, 2026-12-01): its colors, and its Tick-Tock extras (`ticktock/theme.json` inside the style) for shape, texture, motion and sound, else Ember's. | Built. |
| IceTheme | An IceTheme receiver: it turns an IceTheme into a theme document and feeds it in place of, or under, the `ticktock` source. | Planned; no code yet. |

- **Switching is live.** Setting `ActiveTheme.themeSource` swaps every pie and every `ThemePalette` at once. It follows `ticktockrc [Theme] Source` and `Name` live (`ThemeSettings`, `docs/settings-conventions.md`), which the shell's settings page writes; the `TICKTOCK_THEME_SOURCE` environment variable (`ticktock` or `plasma`), when set, wins over `Source` for development.
- **The Plasma source** reads the active Plasma style with `PlasmaStyle` (`docs/plasma-theme.md`, "The plasma theme source"). The style is the one `plasmarc [Theme] name` names, read through KConfig (Plasma 6's `kdedefaults` layer included).
  - **Colors** come from the style's own `colors` file, read with KColorScheme as KSvg reads it for plasmashell. A style with none (Breeze, `default`) gives the application palette, which the KDE platform theme fills from the user's color scheme and accent.
  - **Everything else** comes from the style's Tick-Tock extras folder when it has one (a version 3 theme, so what it leaves out is Ember's), else from Ember.
  - The colors are laid over that theme with `Theme.colorOverride`. Each token is the color that plays its part, at the alpha Ember gives that token: `surface` is the window color, `label` the window text, `accent` the highlight (Plasma's accent), `accentLabel` the highlighted text, `hub` the view background, `hubLabel` the view text, and `raised` the button background. The edges, fills and ticks are the window text at Ember's alphas. That mapping is a PLACEHOLDER (docs/status.md, Open points 22).
  - It follows changes live: a new style in `plasmarc` (KConfigWatcher) or a palette change.
  - Without KDE Frameworks' KConfig and KColorScheme (the Plasma-free build), it knows no style and follows the application palette over Ember.
- **The seam for IceTheme:** a source is anything that produces a theme document. Folder themes go through `Theme.source`; generated documents go through `Theme.document` (an inline document with no files of its own, whose missing parts, files included, are Ember's); `Theme.colorOverride` lays a source's colors over another's document (the Plasma style's colors over its extras). An IceTheme receiver will be one more generated source. The setting and the order of precedence stay the same, so components need no change.

## The document

UTF-8 JSON. Conventions: durations in milliseconds at the shell's **Standard** speed; lengths in logical pixels at zoom 1, or fractions of the pie's radius where the key says so; the only angles are drawing angles (a gap, the hand's width), never a slice's direction; colors as `"#rrggbb"` or `"#rrggbbaa"` (alpha last, unlike Qt's `#aarrggbb`); levels from 0 to 1.

```json
{
  "format": "org.ticktock.theme",
  "version": 2,
  "id": "org.ticktock.ember",
  "name": "Ember",
  "author": "Tick-Tock contributors",
  "themeVersion": "0.1.0",
  "license": "GPL-2.0-or-later",
  "description": "The default look ...",
  "shape": { ... },
  "colors": { ... },
  "texture": { ... },
  "animation": { ... },
  "sounds": { ... }
}
```

| Key | Type | Required | Meaning |
|---|---|---|---|
| `format` | string | yes | Always `"org.ticktock.theme"`. |
| `version` | whole number | yes | The format version, 1 to 3. Keys marked "version 2" below are read only from a version 2 or 3 document. |
| `id` | string | yes | Reverse-DNS in lower case (`a-z`, `0-9`, `.`, `-`), at least one dot. Names the installed folder. |
| `name`, `author`, `license` | string | yes (version 3: `name` only) | A pack's name, author and license (artbook p. 30). `license` is an SPDX expression. |
| `themeVersion` | string | yes (version 3: no) | The theme's own version (the pack's "version" on p. 30; named apart from the format's `version`). |
| `description` | string | no | One line for pickers. |
| `shape`, `colors`, `texture`, `animation`, `sounds` | objects | yes (version 3: no, Ember's) | Below. |

### `shape`: the disc, slices and hub

| Key | Type | Default | Meaning |
|---|---|---|---|
| `disc` | `"glass-disc"`, `"petals"`, `"orbit"`, `"facets"`, `"dial"`, `"outline"` | required | The shape family, from the artbook's six specimens (p. 27): Ember's glass disc with clock ticks, Petal's separate rounded petals, Orbit's buttons on an orbit, Facet's ring of facets, Analog's dial, Wire's outlines. Version 1's renderer draws `glass-disc` and `petals`; the others draw as the glass disc until they are built. |
| `hub` | `"disc"`, `"ring"` | `"disc"` | The hub drawn filled, or as a ring. Its size is the engine's. |
| `sliceGap` | 0 to 20 | 0 | Drawn gap between slices, in degrees measured at the rim (drawn as a straight gap). The targets keep no gap. |
| `cornerRadius` | 0 to 40 | 0 | Rounding of slice corners. |
| `edgeWidth` | 0 to 8 | 1 | The disc's or slices' edge line. |
| `ticks` | object | none | Clock ticks round the rim (rule 1.17): `count` (0 to 120, required in the object), `majorEvery` (0 to 60), `length` (fraction of the band, 0 to 0.5, default 0.1), `width` (0 to 8, default 1). |
| `aimHandWidth` | 0 to 8 | 0 | Version 1's aim hand, a line that follows the pointer to a nub on the rim; 0 for none. |
| `discOuter` | 1 to 1.5 | 1 | Version 2. The drawn disc's radius as a multiple of the pie's radius (Ember: 1.129, room for the ticks outside the slices). Other surfaces read the result as `ActiveTheme.outerRadiusFactor` (1 for petals) and size from `radius * factor`. |
| `sliceInset` | 0 to 20 | 0 | Version 2. Drawn slices start this many pixels outside the hub (Ember: 6). |
| `dimmedOpacity` | 0.1 to 1 | 0.35 | Version 2. How much of a dimmed slice shows (rule 2.30; the looks spec's dim layer leaves 34 percent showing). |
| `aimedScale` | 1 to 1.5 | 1 | Version 2. The aimed slice grows by this (Petal: 1.12). Drawn only; the target is unchanged. |
| `minIconSize` | 0 to 48 | 16 | Version 2. On-screen logical pixels, not zoomed, at the reference text size (10 pt at 96 DPI; larger text raises it, `PieController.perceivedScale`). When the aimed slice's icon is smaller than this at rest (zoomed out, or a narrow slice), a pill outside the rim shows it larger; 0 for never. Ember: 33.6, its normal icon (`labels.size × labels.icon`), so the pill comes as soon as an icon is below normal. |
| `previewIconSize` | 16 to 96 | 28 | Version 2. The icon in that pill, in the same pixels, and never smaller than `minIconSize`. Its margin and its gap past the rim are the engine's (`PieController.previewMargin`, 6 at the reference text size). |
| `ticks.band`, `ticks.boundary` | `{from, to}`, `{from, to, width}` | none | Version 2. Where the ticks sit, in pixels from the pie's rim (positive outside): the `count` ticks in `band`, and a longer tick on every boundary between slices in `boundary`. With `band`, `majorEvery` and `length` are not used. |
| `handArc` | object | none | Version 2. The aim hand as an arc on the hub's edge with a notch pointing out (Ember): `depth` (the arc runs from the hub radius minus this to the hub radius), `spanFraction` and `maxHalfSpan` (its half width: that fraction of the aimed slice's span, at most that many degrees), `notchFrom`, `notchTo` (the notch, from the hub radius plus these) and `notchWidth` (degrees at its base). Replaces the version 1 line. |
| `labels` | object | none | Version 2. `size` (the label size, 6 to 40), `icon` (icon size as a multiple of it), `aimedIcon` (the aimed slice's icon) and `aimedName` (read and kept, but no longer drawn: no name goes under an icon, the hub names the aimed slice, and a slice without an icon draws its label at `size`; maintainer, 2026-12-04). `icon` and `aimedIcon` are upper limits: a narrow slice draws its icon smaller so it is never cut off. |
| `clockShadow` | object | none | Added 2026-12-06 (additive, version 2; older readers warn and skip it). A soft shadow under the Timepiece's clock, as fractions of the clock's size: `blur`, `offsetY`. Its color is `colors.shadow`. Ember: 0.22 and 0.06 (the Timepiece's former placeholders). Read it as `ActiveTheme.theme.shape.clockShadow`. |
| `shadow` | object | none | Version 2. A soft shadow under the disc, as fractions of the pie's radius: `size` (the circle), `blur`, `offsetY`. Its color is `colors.shadow`. |
| `flashBand` | `{from, to}` | none | Version 2. Where the rim flash is drawn, in pixels from the rim (Ember: 3 to 16, over the crossed slice). Without it, a line just outside the rim. |
| `outline` | `{path, center, specimen}` | none | Version 2. Each slice's drawn outline (Petal's petal): `path` uses absolute `M`, `L`, `C`, `Q` and `Z` commands only (at most 512 characters), with the slice's center line pointing up and (0, 0) `center` pixels from the hub, in a specimen whose pie radius is `specimen`; it is scaled by the pie's radius over `specimen`. Drawing only: the target is still the whole sector. |

The hub's radius, the pie's radius and every slice's sector stay the engine's. Where the looks spec draws its specimen with another hub size (Ember 0.36 of the radius, Petal 0.207), the theme follows the engine's hub; the spec's hub sizes are listed for tick-tock-pie-engine (`docs/status.md`, Interface needs).

**Round a control.** Around a control in the pie's place, such as the A to Z reel, the look draws the disc's band, rim and ticks; the control draws inside the pie's radius. `Theme.controlRingOuter(radius, zoom)` (`ActiveTheme.theme.controlRingOuter`, from 2026-12-13) says how far that ring reaches from the control's centre, its hairline included, for a control of `radius` at `zoom`:
- with a glass disc: `radius × discOuter + edgeWidth × zoom / 2`;
- with a theme that draws no ring there (petals): `radius`.

tick-tock-controls places what orbits the control (the reel's Back and More) at that reach plus its own gap. The ring takes each zoom notch's size at once, as the control does. It follows the control's own zoom where the engine gives one (`PieController.controlCenter`, `controlRadius`, `controlZoom`), else the pie's.

**While a control eases to its zoom**, whoever draws it sets `controlRingZoom` on the look (`PieView.lookItem`) to the zoom the control is drawn at right now, and `controlRingCenter` to its centre then (a point, as `controlCenter`; near a screen's edge a growing control also moves), so the ring moves exactly with it. `0` and `undefined`, the defaults, follow the engine. The ring is drawn once and then only moved and scaled, so setting it on every frame costs next to nothing (2026-12-16). `controlRingShown` puts the ring round a control that is no reel: for a reel opened from within one, the music control's players.

### `colors`: the tokens

The ten version 1 tokens are required, so a theme reads the same in every component. Version 2 adds optional tokens; the renderer gives every component the fallback in brackets when a theme leaves one out.

| Token | Used for |
|---|---|
| `surface` | The disc or the slices. |
| `surfaceEdge` | Their edges, the lines between slices, the hub's ring at rest. |
| `label` | Slice labels, and monochrome icons (tinted like Plasma tints them). |
| `labelMuted` | The hub's line of metadata (rule 1.3). |
| `accent` | The single accent: what is aimed or live (rule 1.17). |
| `accentLabel` | A label or icon on the accent. |
| `hub` | The hub's fill. |
| `hubLabel` | The hub's name. |
| `tick` | Clock ticks. |
| `link` | Links between the nodes of a chain. |
| `fill` | Version 2. A slice at rest, over the disc [none]. |
| `fillEdge` | Version 2. A slice's outline [none]. |
| `hubEdge` | Version 2. The hub's outline [`surfaceEdge`]. |
| `tickMinor` | Version 2. The ticks between the boundary ticks [`tick`]. |
| `flash` | Version 2. The chosen slice's select flash [`accent`]. |
| `danger`, `dangerLabel` | Version 2. A destructive slice's fill [Ember's, `#ff5a5a1a`] and its icon and label [`label`]. The renderer treats pull slices (menu format version 2, rule 2.14) as destructive. A missing `danger` is Ember's, never an empty color: a pull must stay visibly red. |
| `shadow` | Version 2. The shadow under the disc [none]. |
| `accentFill` | Version 2 (2026-12-07). A lit control's fill: a bead pill, a recall control that is on, the Timepiece's aim hand [`accent`]. Ember `#f2a516`, the shade the components drew (PLACEHOLDER: the artbook names one amber, `#ffb23f`). |
| `attention` | Version 2 (2026-12-07). What needs attention: a tray peek's dot, a lit outline (rule 4.12) [`accent`]. |
| `callAnswer`, `callDecline`, `callLabel` | Version 2 (2026-12-07). A call's Answer and Decline buttons and the mark on them [Ember's `#2f7d57`, `#8c2f2f`, `#ffffff`; PLACEHOLDER, the components' values]. |
| `peekDisc`, `peekRim`, `peekGlyph` | Version 2 (2026-12-07). A tray peek's glass disc, its rim, and a letter on it when there is no icon [`surface` at 90 %, `label` at 22 %, `label`]. Ember's rim `#ffffff38` and glyph `#ffffff`. |
| `fills` | Version 2. A list of 1 to 32 colors, one per slice by slice index, repeating (Petal) [`surface`]. |
| `raised` | Version 2 and later (added 2026-11-30, see the version history). A raised surface over the `surface`, such as the Timepiece's core pill [`fill` laid over `surface`]. `ThemePalette.raised`. |

The looks spec names some tokens differently: its `disc` is `surface`, `rim` is `surfaceEdge`, `fillStroke` is `fillEdge`, `hubStroke` is `hubEdge`, `hubTitle` is `hubLabel`, `hubSub` is `labelMuted`, `labelOnAccent` is `accentLabel`; the boundary ticks' color is `tick` and the minor ticks' `tickMinor`. Its `dimmed` overlay (the disc's color at 66 percent over the slice) is `shape.dimmedOpacity` (0.34).

### `texture`: the surface

| Key | Type | Default | Meaning |
|---|---|---|---|
| `material` | `"glass"`, `"matte"`, `"flat"`, `"metal"` | required | A label for the settings and for people reading the theme: glass is translucent with a sheen, matte is opaque with a grain. No renderer draws from it; the look comes from `opacity`, `sheen` and `grain`, which a theme sets to match (audit TH-22). |
| `opacity` | 0 to 1 | 1 | Of the surface. |
| `sheen` | 0 to 1 | 0 | Light falling across the surface. |
| `grain` | 0 to 1 | 0 | Strength of `image` over the surface. Needs `image`. |
| `backgroundBlur` | 0 to 1 | 0 | Version 1. A hint to the host: how much to blur what is behind the pie (the glass). |
| `backdropBlur` | 0 to 64 | none | Version 2. How much to blur what is behind the pie, in logical pixels (Ember: 20). The renderer exposes it as `ThemedLook.backdropBlur` (a version 1 hint maps to 0 to 32 px); the host applies it (KWin's blur, host layer). |
| `image` | path | none | A texture, tiled across the surface and anchored to the screen so it lies still across slices. |

### `animation`: opening, aiming and closing

`openStyle` is one of `"bloom"` (Ember: out of the hub), `"unfold"` (Petal: one slice after another, clockwise), `"travel"`, `"swing"`, `"sweep"`, `"draw"` (Orbit, Facet, Analog, Wire; drawn as bloom until built). Then one object per effect. The version 1 effects are **all required**, so every effect is timed explicitly:

| Effect | Speed setting it follows | Meaning |
|---|---|---|
| `open` | Pie opening | The pie opening. `from`: where the scale starts (0 to 1). |
| `close` | Pie closing | The pie folding away after a choice or a cancel. `from`: where it ends. |
| `aimFill`, `aimDrain` | Aim highlight | The aimed slice filling, and draining as the aim moves on. |
| `rimFlash` | Aim highlight | The rim flash on each crossing: the visual partner of the aim sound (rule 1.18). |
| `hubLabel` | Hub label | The hub's text changing. |
| `submenu` | Child rings and node chains | A submenu opening. `from` as for `open`. |
| `zoom` | Pie zoom | Each zoom step. |
| `aimHand` | none | How closely the aim hand trails the pointer; movement that follows the hand has no speed setting (shell settings list). |

Version 2 adds these effects, each optional; an effect a theme leaves out happens at once (or, where named, uses another effect):

| Effect | Meaning |
|---|---|
| `selectFlash` | The chosen slice flashes in `colors.flash`, then the pie closes. |
| `flip` | A flip slice turns over like a card about its center line to show its new state (rule 2.12). |
| `aimHandSwing` | The hand swinging to a slice stepped to by keys or a pad (the pointer's own movement uses `aimHand`). |
| `aimHandFade` | The hand fading in and out. |
| `submenuLink` | A chain's link drawing on [`submenu`]. |
| `childRing` | A child ring opening [`submenu`]. |
| `submenuFold` | Back: the level left folding away. |
| `submenuRegrow` | Back in a chain: the parent growing back from its node, after its `delay`. |
| `controlSlicesOut` | A control opening in the pie's place: the slices going (and coming back after it). |
| `controlIn`, `controlBackOrbit` | The control blooming in after its `delay`, and the way back from it, for a look that does not morph. tick-tock-controls eases the music control's pills in `controlIn`'s time. |
| `controlGather` | The morph from a pie to a control (2026-12-16): the slices become one ring. |
| `controlHold` | The light that runs round the ticks while the control is not there yet: its way from the chosen slice to the far side, once. |
| `controlBecome` | The ring gives way to the control, no sooner than its `delay` after the choice. |
| `controlReturn` | Back: the control becomes the pie again, in one go. |

In the morph's four, `duration` and `delay` count; their movement is the design's own (in-out cubic), played by a shader. Where it cannot be drawn (petals, a hollow ring, no shaders) or effects are off, the pie waits as it is and cross-fades in 120 ms.

Each effect is `{ "duration": 0 to 2000, "easing": ..., "from": 0 to 1 }`, with `easing` one of `linear`, `in-quad`, `out-quad`, `in-out-quad`, `in-cubic`, `out-cubic` (default), `in-out-cubic`, `out-back`, and in version 2 also `"cubic-bezier(x1, y1, x2, y2)"` as in CSS (x from 0 to 1, y from -2 to 3, so an overshoot can be written). In version 1, `from` is only on `open`, `close` and `submenu`: where the scale starts, or for `close` where it ends. Version 2 adds, on any effect: `to` (`close`: the scale it ends at, wins over `from`), `opacityFrom` (the opacity at the start, or for `close` at the end; 0 by default on `open`, `close` and `submenu`, 1 elsewhere), `delay` (0 to 2000 ms), `stagger` and `each` (one slice after another, clockwise from 12 o'clock: milliseconds between starts, 0 to 500, and each slice's own duration) and `fromDistance` (slices start this many pixels from the hub's center). **Speed settings scale durations** (shell settings list, "Animation speed": Off 0, Faster 0.5, Fast 0.75, Standard 1, Slow 1.5, Slower 2, per effect over an All effects master); Off makes every effect instant, which covers reduced motion. **No timing ever delays input**: the engine has chosen before anything animates.

### `sounds`: feedback and ambiance

```json
"sounds": {
  "feedback": {
    "aim":    { "file": "sounds/glass-tick.wav", "volume": 0.6 },
    "select": { "file": "sounds/soft-chime.wav", "volume": 0.7 }
  },
  "ambiance": { "file": "sounds/warm-room-tone.wav", "volume": 0.25 }
}
```

`feedback` maps events to `{ "file", "volume" }`; an event without a sound is silent. Events (case study p. 63): `open` (a pie is summoned), `aim` (the aim crosses into a slice: the tick), `select`, `back`, `cancel`, `submenu`, `detent` (each step of a dial; the looks spec's `dial` sound), `notch` (a detent dial's stop, and the pull past the rim locking into its notch, with the haptic click), `flip` (a flip slice switching on, and off unless `flipOff` is set), `flipOff` (version 2), `tick` (a light ratchet wherever there is a haptic tick: each aim crossing, a dial's detent, a reel's step; the pie look plays it, not `aim`, which it no longer plays; at most one per 28 ms, each a little quieter when they come quickly: 1.5 dB less each time the pause since the last one halves below 150 ms, so about 3.6 dB at full speed (maintainer, 2026-12-17); a theme without it ticks with its `aim` sound; other components call `FeedbackSounds { theme: ActiveTheme.theme }`.`tick()`), `notificationArrive` (the looks spec's `notification`), `notificationFold`, `timepieceDodge`, `timepieceWake`, `pull` (a loop: a destructive slice sliding out toward its notch, see below). Unknown events warn and are ignored. `ambiance` is a loop for the Table (rule 1.18), played by the Table, not by the pie: where the PipeWire backend is installed it loops in the same stream as the feedback sounds (`LoopSound`, `SoundLoops` in `src/renderer/soundbackend.h`; seamless, a mono file 3 dB down in each channel), else the Table plays it with Qt's media player.

`pull` (maintainer, 2026-12-20) follows the hand. The file is a seamless loop, recorded as it sounds just before the notch. `FeedbackSounds.slide(amount)` plays it an octave lower and 8 dB quieter where the pull starts, brings both up with the hand and back down with it, and lowers it to a fifth of its level while the hand rests. `endSlide()` ends it: at the snap (where `notch` takes over), on release, back inside the rim. Its volume follows the notch's own level and every rule below, all the time it sounds. It needs a sound backend that loops (`SoundLoops`; the pitch is `SoundLoopPitch`). Without one, or with a version 1 or 2 theme that has no `pull`, the theme's `tick` follows the hand instead, 14 ticks to the notch, denser toward it. A version 3 theme without one gets Ember's, as for every sound. `play("pull")` plays nothing.

Version 2 adds `loudness` to a sound: the loudness its file is mastered to, in LUFS at full system volume (momentary, ITU-R BS.1770, for feedback; integrated for the loops, `ambiance` and `pull`), -70 to 0. It is a record for the people making and checking a theme; the renderer plays the file at `volume` as before (default 1), so the file itself carries the level.

A theme's `volume` is its own mix, under the person's levels: the shell multiplies it by the feedback or ambiance volume and the event's own level, and Theme sounds off silences both (shell settings list, "Sound"; whether there is also an All sounds master is an open design question). The rules that stay fixed (rule 1.18) are the shell's, not the theme's: every sound has a visual partner (the theme's `rimFlash` for `aim`, the fill and fold for `select`, the opening for `open`), and the shell is silent behind fullscreen apps and in Do not disturb and ducks under playing media. `FeedbackSounds` applies the second through `SoundGate`, one per process: it follows Do not disturb (tick-tock-notifications), MPRIS players and the Timepiece on the session bus. The Timepiece's `Presence` "behind" (a fullscreen app on top on its screen, rule 4.20) is `SoundGate.fullscreen`; without a Timepiece a host that can see windows may set it. Over a fullscreen app only an incoming call sounds (`FeedbackSounds.overFullscreen`; maintainer, 2026-12-17), and Do not disturb still silences it. Ducking is to half the volume (PLACEHOLDER, `SoundGate::DuckLevel`). A burst of one event sounds once (`FeedbackSounds::EventGapMs`, 150 ms); `detent` follows a dial step by step and keeps the tick's pace, 28 ms. Files are WAV in version 1 (PCM, 16 or 24-bit, at 48 kHz: a theme's own files are checked when it loads, and anything else is listed in `Theme.warnings`), because the playback paths play WAV with no decoder in between: the native PipeWire backend where it is installed (`ticktock_sound_pipewire`, one stream "Tick-Tock sounds" with media.role Event, mixed on PipeWire's real-time thread and inactive between sounds; `src/renderer/soundbackend.h`), else Qt Multimedia's `QSoundEffect` (latency of both measured in `docs/status.md` and `docs/status/2026-12-13-sound-pipewire.md`). Kando's sound themes are the precedent (a file and a volume per event); Kando's pitch ranges are left out: only a loop in the backend can vary its pitch (`pull`).

### `appearance`: dark or light, for applications (optional, version 2 on)

```json
"appearance": { "mode": "dark", "colorScheme": "TickTockEmber" }
```

What the theme is and asks of applications (maintainer, 2026-12-13):
- `mode`: `dark` or `light`.
- `colorScheme`: the KDE color scheme that says so (letters, digits, `-`, `_`, `.`; at most 64). Without it, BreezeDark or BreezeLight for the mode.

Ember: dark, `TickTockEmber`. A theme without the key asks for nothing. In version 3 it is the one section never taken from Ember: a theme says itself whether it is dark or light.

**When it applies.** Through Plasma's Global Theme (maintainer, 2026-12-25: the app colors row on Look and Sound went with the move into Plasma's categories). The Ember global theme's defaults set `ColorScheme=TickTockEmber` (`plasma/look-and-feel/ember/contents/defaults.in`), so picking Ember in System Settings → Global Theme gives apps its dark colors, and Colors changes them. Tick-Tock no longer runs `plasma-apply-colorscheme` itself; `[Theme] AppColors` and `ticktockstaterc [AppAppearance]` are no longer read. The key stays in the format, for the front end of the later reskin.

**What applications hear.** Tick-Tock keeps its own configured mode; whatever mode is configured is what is reported. Applications that follow the system learn the system theme's real mode through the color scheme:
- the portal's `org.freedesktop.appearance color-scheme` (xdg-desktop-portal-kde);
- GTK's `gtk-application-prefer-dark-theme` and gsettings `color-scheme` (kde-gtk-config);
- Qt's `QStyleHints::colorScheme()` under the KDE platform theme.

All three call a scheme dark when its window background is darker than its window text. Ember's global theme, its TickTockEmber color scheme and its Plasma style's colors are dark by that rule (`plasma.color_scheme` `emberReadsAsDark`; `plasma.dark`: Qt reports Dark with Ember applied, where the KDE platform theme is installed).

Applications with their own explicit setting are left alone: Tick-Tock provides the signal and never forces an application's theme.

### `icons`: the icon sets a theme brings (optional, version 2 on)

```json
"icons": { "apps": "org.ticktock.ember" }
```

`apps` names an installed icon theme (letters, digits, `-`, `_`, `.`; at most 64). While this is the Tick-Tock theme, Tick-Tock draws apps with that theme's app icons, whatever Plasma's own icon theme is (maintainer, 2026-12-16): `apps/scalable/<name>` for an app, and `kinds/<kind>` for the person's default app of a kind. docs/app-icons.md, has the rules.

Ember: `org.ticktock.ember`. A theme without the key changes no icon. Like `appearance`, it is never taken from Ember in version 3. The `plasma` source never uses it. The person can turn it off ("Ember's app icons", `[Theme] AppIcons`).

### `fonts`: the faces of the theme's own text (optional, version 2 on)

The faces the pie's own text is set in, by role. Each role is an object with `family` (required), `style` (the face's style name, such as `"SemiBold"`) and `weight` (100 to 900, default 400):

| Role | Where |
| --- | --- |
| `display` | display text drawn large (Ember: Sora Light) |
| `hub` | the hub's name of the aimed slice, and a hubless pie's plate (Ember: Sora SemiBold) |
| `label` | slice labels, and the aimed slice's preview pill (Ember: Figtree Bold) |
| `detail` | the line under a name: the hub's, the preview's and the plate's (Ember: Figtree Medium) |

```json
"fonts": { "hub": { "family": "Sora", "style": "SemiBold", "weight": 600 } }
```

A role applies only where its family is installed; a role that is not set, or not installed, keeps the system font and the weights the look uses without it. Give `style` where the family's files may carry wrong weights: the renderer picks the face by its style name (`docs/fonts.md`, Sora's case). A theme sets faces, never sizes: sizes follow the look and the zoom.

## Reading rules and versions

- `format` must be `"org.ticktock.theme"`; `version` must be a whole number from 1. A **newer version is refused whole**, never half read: a version 1 reader refuses a version 2 document.
- A version 2 key in a version 1 document is unknown there: it warns and is ignored, and a `cubic-bezier` easing refuses the document (it is not a version 1 easing).
- Versions 1 and 2: a missing required key, a value out of its range, an unknown enum value, a bad color or an unsafe path refuses the document, with every reason listed. Version 3: each of these takes Ember's value for that key, with a warning ("Ember is the default" above).
- **Unknown keys warn and are ignored** (as in the menu format), so a version 1 reader can read a later minor addition safely. Keys that reach into order or behavior are never "unknown": they refuse the document.
- A future version that adds a required key, or changes a meaning, raises `version` (version 3 changed what a missing or malformed key means).

## Using a theme (renderer, `org.ticktock.themes`)

Every component that draws a pie takes the active theme's look; the engine's `PlaceholderLook` (the desktop's colors) is only for testing the engine without a theme:

```qml
import org.ticktock.pieengine
import org.ticktock.themes

PieView { controller: pie; look: ActiveTheme.look }          // the active theme: Ember by default
ThemePalette { id: themePalette }                          // in place of SystemPalette
```

- `ActiveTheme` (a singleton) has `themeSource` (`"ticktock"` or `"plasma"`, see "Theme sources") and holds the one active `Theme` (`ActiveTheme.theme`: the theme `ActiveTheme.source` names, or Ember when the source is empty, does not load or is refused; the shell's Theme setting will set the source) and `ActiveTheme.look`, a `ThemedLook` in it. `ActiveTheme.loaded` is the named theme as loaded, with its `errorString`.
- `ThemePalette` replaces `SystemPalette { id: palette; ... }`: give it the id `themePalette` and read `themePalette.highlight` and so on, **never the id `palette`**. Every Qt Quick item has its own `palette` property (the desktop's colors), and inside a nested component (a delegate, a `Loader`'s or `Repeater`'s component) that property is found before an outer id of the same name. `colorGroup` is accepted and does nothing.
- `ThemePalette` has `SystemPalette`'s color properties, taken from the active theme: `highlight` and `accent` are the theme's `accent`, `highlightedText` its `accentLabel`, `window` its `surface`, `windowText`, `text` and `buttonText` its `label`, `base`, `alternateBase` and `toolTipBase` its `hub`, `button` its `raised`, `mid` its `hubEdge` (a hairline), `danger` the hue of its `danger`, solid and `dangerLabel` its `dangerLabel` (additions to `SystemPalette`'s names, for destructive controls), `dark` its `tickMinor`, `light` its `hubEdge` (each laid over the surface, so every role is solid), `midlight` the `hubEdge` over the hub, `placeholderText` its `labelMuted`, `toolTipText` its `hubLabel`, `link` its `accent` (text links, such as a notification body's: Ember's is 10.5:1 on its surface; the `link` token is the chain's stroke), `shadow` its `shadow` (black when none). A bridge for surfaces not yet designed as theme tokens (docs/status.md, Open points 19). It also has `hairline` (the theme's `surfaceEdge`, with its alpha) and `edgeWidth` (`shape.edgeWidth`), so a component's edges follow the theme rather than a fixed 1 px.
- `ThemePalette` has `SystemPalette`'s color properties, taken from the active theme: `highlight` and `accent` are the theme's `accent`, `highlightedText` its `accentLabel`, `window` its `surface`, `windowText`, `text` and `buttonText` its `label`, `base`, `alternateBase` and `toolTipBase` its `hub`, `button` its `raised`, `mid` its `hubEdge` (a hairline), `danger` the hue of its `danger`, solid and `dangerLabel` its `dangerLabel` (additions to `SystemPalette`'s names, for destructive controls), `dark` its `tickMinor`, `accentFill`, `attention`, `callAnswer`, `callDecline`, `callLabel`, `peekDisc`, `peekRim` and `peekGlyph` the tokens of the same names (additions, for the shell's components; the peek disc keeps its alpha), `light` its `hubEdge` (each laid over the surface, so every role is solid), `midlight` the `hubEdge` over the hub, `placeholderText` its `labelMuted`, `toolTipText` its `hubLabel`, `link` its `accent` (text links, such as a notification body's: Ember's is 10.5:1 on its surface; the `link` token is the chain's stroke), `shadow` its `shadow` (black when none). A bridge for surfaces not yet designed as theme tokens (docs/status.md, Open points 19).

A host that sets its own theme, speeds and sound settings builds the look itself:

```qml
import org.ticktock.pieengine
import org.ticktock.themes

Theme { id: currentTheme; source: "ember" }       // a shipped name, an installed id, or a folder
PieView {
    controller: pie
    motionScale: allEffects                         // the All effects speed
    look: Component {
        ThemedLook {
            theme: currentTheme
            effectSpeeds: ({ open: 1, close: 1, aim: 1, hubLabel: 1, submenu: 1, zoom: 1 })
            feedbackVolume: allSounds * feedback
            soundLevels: ({ aim: 1, select: 1 })
            soundMuted: fullscreenOrDoNotDisturb
        }
    }
}
```

- `Theme` reads a theme through the core's reader and exposes its tokens (version 2 tokens resolved to their fallbacks) and its `formatVersion`; `status` is `Ready` or `Error` with `errorString`. A look given a theme that is not ready draws Ember.
- `ThemedLook.backdropBlur` is the blur the host should apply behind the pie, in logical pixels.
- `ThemedLook` is the look: it follows tick-tock-pie-engine's look contract. Name the `Theme` something other than `theme` in the enclosing scope (`theme: theme` binds the property to itself).
- `FeedbackSounds` (`ThemedLook.sounds`) plays the feedback sounds and reports each one through `played()`, also when muted or built without Qt Multimedia.
- `ThemeIcon` draws a freedesktop icon, tinting monochrome icons with a theme color, and an app with the theme's own icon where it has one (`icons.apps`; `app` is the desktop file id, where you know it); `TextureFill` paints a theme texture.
- `Theme.ambiance` is `{url, volume}` for the Table to loop.
- A theme loaded from a folder or installed reloads when its `theme.json` changes on disk (`loaded()` again), so an author sees an edit at once.

## Version history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-11-29 | First version (milestone M6). |
| 3, addition | 2026-12-16 | The motions `animation.controlGather`, `controlHold`, `controlBecome` and `controlReturn`, the morph from a pie to a control (read from version 2 documents on; from Ember where missing in version 3). Optional keys: older readers warn and ignore them. |
| 3, addition | 2026-12-16 | `icons` (`apps`): the icon theme whose app icons Tick-Tock draws with this theme (read from version 2 documents on; not taken from Ember in version 3). `ThemeIcon.app` and `ThemeSettings.appIcons` in the renderer. An optional key: older readers warn and ignore it. |
| 3, addition | 2026-12-15 | `overview.handBadge`, the badge color of a group the person made (read from version 2 documents on). An optional key: older readers warn and ignore it. |
| 2, clarified | 2026-12-15 | `shape.minIconSize` is compared with the icon at rest, at the environment's text size, and the pill's icon is never below it (pie engine #120). Ember sets it to its normal icon, 33.6. |
| 3, addition | 2026-12-13 | `appearance` (`mode`, `colorScheme`): whether the theme is dark or light for applications, applied only on a pick in the Look settings (read from version 2 documents on; not taken from Ember in version 3). `Theme.controlRingOuter(radius, zoom)` in the renderer. An optional key: older readers warn and ignore it. |
| 3, addition | 2026-11-30 | The color token `raised` (read from version 2 documents on). An optional key, so older readers warn and ignore it and draw the fallback; no version change (reading rules: unknown keys warn). |
| 3 | 2026-11-30 | Maintainer decision: every themeable key is optional and comes from Ember, key by key; a malformed value is Ember's with a warning; only `format`, `version`, `id` and `name` are required. No new keys. A version number rather than a minor addition, because a version 2 reader refuses a document with keys missing; with version 3 it refuses it as newer instead of listing missing keys. Versions 1 and 2 read as before. |
| 2 | 2026-11-30 | The looks spec (artbook edition 5.13): `cubic-bezier` easings; `to`, `opacityFrom`, `delay`, `stagger`, `each`, `fromDistance` on effects; the effects `selectFlash`, `flip` (rule 2.12), `aimHandSwing`, `aimHandFade`, `submenuLink`, `childRing`, `submenuFold`, `submenuRegrow`, `controlSlicesOut`, `controlIn`, `controlBackOrbit`; the shape keys `discOuter`, `sliceInset`, `dimmedOpacity`, `aimedScale`, `ticks.band`, `ticks.boundary`, `handArc`, `labels`, `shadow`, `flashBand`, `outline`; the color tokens `fill`, `fillEdge`, `hubEdge`, `tickMinor`, `flash`, `danger`, `dangerLabel`, `shadow`, `fills`; `texture.backdropBlur`; the sound event `flipOff` and a sound's `loudness`. Additive: every version 1 document reads unchanged. A version number rather than a minor addition, because version 1 readers refuse curves and values they do not know rather than ignore them. |

## The shipped themes

Release 1 ships **Ember** only (rule 1.17; maintainer decision 2026-11-30). **Petal** stays in the repository as the second-theme test's theme and is not installed.

Ember's values are the **looks spec's** (artbook edition 5.13, tick-tock-shell `docs/design/looks-spec.md` and `looks-spec.json`, plates pp. 27 to 29), final: those the book draws, and those set by approval on 30 Nov 2026 (marked "approved"). Where each value in `themes/ember/theme.json` comes from:

| Ember value | Looks spec |
|---|---|
| `shape.discOuter` 1.129 | shapes.ember.geometry.discOuter (R + 18 at R 140) |
| `shape.sliceInset` 6 | geometry.sliceInner: hub + 6 px |
| `shape.sliceGap` 1.4 | geometry.gapDeg |
| `shape.cornerRadius` 0 | geometry.cornerRadius |
| `shape.edgeWidth` 1.5 | geometry.rimWidth; colors.rim and colors.hubStroke at 1.5 px |
| `shape.ticks`: 60, band 9 to 14 width 1, boundary 4 to 14 width 2, round caps | geometry.ticks (perTurn, minor, boundary, cap) |
| `shape.handArc`: depth 5, spanFraction 0.45, maxHalfSpan 30, notch 1 to 9, 8° | geometry.hand |
| `shape.labels`: icon 2.4, aimedIcon 2.16, aimedName 0.74 | geometry.iconSize |
| `shape.labels.size` 14 | **Not in the spec** (it gives sizes as multiples of the label size): read off plate p. 27, about 14 px at R 140. Open point. |
| `shape.dimmedOpacity` 0.34 | dimmedOpacity; colors.dimmed (the same dim layer) |
| `shape.shadow`: 1.02, blur 0.08, offsetY 0.05 | colors.shadow |
| `shape.flashBand` 3 to 16 | effects.rimFlash band (approved) |
| `colors.surface` #0e1118 with `texture.opacity` 0.93 | colors.disc rgba(14,17,24,0.84); texture.opacity. 0.93 rather than the artbook's 0.84 since 2026-12-05: over bright content (a cream widget) the glass read grey; the plates show dark glass (maintainer finding, to be routed to the artbook) |
| `colors.surfaceEdge` #ffffff1a | colors.rim |
| `colors.fill` #ffffff0b, `fillEdge` #ffffff12 | colors.fill, colors.fillStroke |
| `colors.label` #e9edf3, `accent` #ffb23f, `accentLabel` #0e1116 | colors.label, accent, labelOnAccent |
| `colors.hub` #151a23, `hubEdge` #ffffff1f, `hubLabel` #ffffff, `labelMuted` #e9edf399 | colors.hub, hubStroke, hubTitle, hubSub |
| `colors.tick` #ffffff8c, `tickMinor` #ffffff2e | geometry.ticks boundary and minor colors |
| `colors.danger` #ff5a5a1a, `dangerLabel` #ff8a8a | colors.danger |
| `colors.shadow` #00000073 | colors.shadow.color |
| `colors.raised` #1d232e | **Not in the spec**: sampled from the plates pp. 92 and 103 (the Timepiece's core pill, by the Timepiece thread). For the artbook to confirm. |
| `colors.flash` #fff3dc | effects.selectFlash color (approved) |
| `colors.link` #ffb23f99 | **Not in the spec**: the accent at 60 percent, a PLACEHOLDER. Open point. |
| `texture`: glass, no sheen, no grain | texture.kind: translucency only, no grain image |
| `texture.backdropBlur` 20 | backdropBlur (approved) |
| `animation.open` 280 ms, ease-out, from 0.55, opacity from 0 | motion (bloom) |
| `animation.close` 220 ms, ease-in, to 0.73, opacity to 0 | effects.close (approved) |
| `animation.selectFlash` 180 ms, ease-out | effects.selectFlash (approved) |
| `animation.aimFill` 120, `aimDrain` 180 ms, ease-out | effects.aimFill, aimDrain (approved) |
| `animation.rimFlash` 320 ms, ease-out | effects.rimFlash (approved; its haptic pulse, 240 ms, is the haptics owner's) |
| `animation.zoom` 240 ms, ease-out | effects.zoomStep (approved; the factor 1.12 is the engine's `zoomStep`) |
| `animation.aimHand` 50 ms linear, `aimHandSwing` 280 ms with overshoot, `aimHandFade` 160 ms | effects.aimHand (approved; fade's curve not given: ease-out) |
| `animation.submenu` 280 ms, `submenuLink` 320, `childRing` 400, `submenuFold` 300, `submenuRegrow` 200 + 280 ms | effects.submenuBloom (approved; the node's and the fold's scale and the fold's curve not given: the bloom's 55 percent and ease-in) |
| `animation.controlSlicesOut` 180, `controlIn` 80 + 280, `controlBackOrbit` 440 ms | effects.controlSwap (approved; curves not given: ease-in, ease-out, ease-in-out) |
| `animation.flip` 360 ms, ease-in-out | effects.flip (approved) |
| `animation.hubLabel` 180 ms, out-quad | **Not in the spec**: the motion studies' guess (90 ms, doubled). Open point. |
| Sounds, each event | sound.ember (descriptions and loudness targets; approved): open -28, aim -30, select -24, back -32, cancel -34, submenu -30, dial (`detent`) -34, notch -27, flip (on and off) -28, notification (`notificationArrive`) -20 LUFS; ambiance -42 LUFS integrated; and (maintainer, 2026-12-08, PLACEHOLDER levels) `notificationFold` -28, `timepieceDodge` -36, `timepieceWake` -32 |

**Ember's sounds** are synthesized from the spec's descriptions by `tools/generate-theme-assets.py` and mastered to its loudness targets; the script prints the measured loudness. Every one is simple enough to synthesize well (glass ticks, taps, a click, a breath of filtered noise, chimes), and synthesis keeps them reproducible and licence-clean. Candidates for recorded or sound-designed assets, if listening finds the synthesis thin: the soft chime, the two-note notification chime and the warm room tone. Listening on real speakers is on tick-tock-shell's Linux machine checklist. The generator also keeps Ember's feedback under a -9 dBTP true peak and checks that, over its loudest 50 ms, no sound meant to be quieter is more than 3 LU louder than one meant to be louder (TH-06); the most repeated sounds keep their main partials out of 2-5 kHz (TH-05, maintainer 2026-12-08). `core.theme_assets` checks the files themselves (format, DC, peak, rumble below 30 Hz, fades and the `loudness` records); the ambiance must carry at least 30 % of its power above 150 Hz, where a laptop speaker plays.

**Petal** follows the spec where the spec covers it: its colors (a fill per petal), the petal outline, `aimedScale` 1.12, the gap and rim width, the dimmed petal (34 percent), the paper grain (fractal noise, 2 octaves, seed 3, warm brown, opacity 0.1; drawn with a value-noise stand-in for SVG's turbulence) and the opening (440 ms, each petal 176 ms, 33 ms apart, from 10 px out, scale 0.3, opacity 0, clockwise from 12). Its close, aim and zoom timings and its sounds stay PLACEHOLDERs: the spec does not give them per theme, and Petal does not ship.

The other shipped looks in the settings list (Tidepool, Graphite, Paper, Signal) are palettes on Ember's shape (artbook p. 29, "Color alone can carry a theme"); they are color-only themes in this format and come next.

## Open points

Listed with their placeholders in `docs/status.md`. In short: the pack file's format and what a pack may carry beyond this (fonts, icon sets, haptic patterns); whether packs may ever run code; whether the shell follows the Plasma color scheme and accent; Ember's label size, link color and hub label timing, which the spec does not give; the shape families still to draw.
