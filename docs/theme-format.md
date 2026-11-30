# The theme format

**Shared interface, owned by tick-tock-themes.** Every component draws with the active theme, and theme packs carry it. A change to this format is opened here as a pull request and reviewed by tick-tock-shell, the integration project, before it merges (CLAUDE.md, "Shared interfaces"). The format carries a version number from its first release (plan section 4; the theme format is part of the portable spec, case study p. 63).

Format version: **1** (milestone M6), **up for review by tick-tock-shell**. Code: `src/core/theme.h` (the model and the reader), `src/renderer/` (loading it for QML and drawing it).

## What a theme can and cannot change

A theme changes the pie's **shape, colors, surface texture, animation and sound** (rule 1.18). It **never changes slice order or how the pie behaves** (rule 1.19): not the order or direction of slices, not what a slice does, not how the pie is summoned, aimed and confirmed, not what the hub does (artbook p. 27). Every opening ends on the same layout, so a practiced stroke lands on the same slice in any theme (artbook p. 28).

The format keeps this by construction, in three layers:

1. **Nothing to say it with.** The format has no key for a slice, an order, a direction, a size that hit testing uses, an action, an input, a shortcut or code. Sizes in a theme are drawing sizes inside the band the engine lays out (gaps, rounding, line widths); the hub's radius, the rim, the ring width, the commit distance and zoom limits belong to the engine (tick-tock-pie-engine, `geometry.h`).
2. **Refused, not ignored.** A document that carries a key that reaches into order or behavior, at any depth, is refused whole: `action`, `actions`, `angle`, `angles`, `bindings`, `code`, `commitDistance`, `direction`, `directions`, `enabled`, `hitTest`, `hubRadius`, `input`, `items`, `keys`, `layout`, `maxSlices`, `menu`, `metrics`, `mode`, `order`, `qml`, `radius`, `ringWidth`, `script`, `scripts`, `shortcut`, `shortcuts`, `slices`, `spanStart`, `targets`, `zoomLimits`, `zoomStep`. Refusing them means no later reader can be tempted to honor them.
3. **No route to the engine.** The renderer draws a theme as a *look* for the engine's `PieView` (tick-tock-pie-engine, `docs/looks.md`). A look reads what the engine laid out and never calls its intents, so even a bug in a look cannot move a slice or change what it does. The second-theme test checks the result: the same strokes choose the same items in Ember and in Petal (`tests/second_theme_test.cpp`).

Themes are **data and assets only**; nothing in a theme runs (the decision log's "Packs cannot run code" is still open; version 1 takes the safe side, see Open points).

## A theme on disk

A theme is a folder:

```
org.example.mytheme/
  theme.json          the document below
  sounds/*.wav        feedback sounds and the ambiance (WAV only in version 1)
  textures/*.png      surface textures (.png, .jpg, .jpeg, .webp or .svg)
```

Every file a document names is a relative path inside its folder: no `..`, no leading `/`, no `\`, no `:` (so no URLs or drive letters), no empty segments. A **theme pack** carries one theme in a single file (artbook p. 30); how that file is packed (an archive of this folder, presumably) is an open point.

Where themes are found: the shipped ones are compiled into the QML module (release 1 ships `ember` only; Petal is a test theme in `themes/petal`, loaded by folder and not installed); installed ones in `$XDG_DATA_DIRS/tick-tock/themes/<id>/theme.json`; or any folder by path.

## The document

UTF-8 JSON. Conventions: durations in milliseconds at the shell's **Standard** speed; lengths in logical pixels at zoom 1; angles never appear; colors as `"#rrggbb"` or `"#rrggbbaa"` (alpha last, unlike Qt's `#aarrggbb`); levels from 0 to 1.

```json
{
  "format": "org.ticktock.theme",
  "version": 1,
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
| `version` | whole number | yes | The format version, 1. |
| `id` | string | yes | Reverse-DNS in lower case (`a-z`, `0-9`, `.`, `-`), at least one dot. Names the installed folder. |
| `name`, `author`, `license` | string | yes | A pack's name, author and license (artbook p. 30). `license` is an SPDX expression. |
| `themeVersion` | string | yes | The theme's own version (the pack's "version" on p. 30; named apart from the format's `version`). |
| `description` | string | no | One line for pickers. |
| `shape`, `colors`, `texture`, `animation`, `sounds` | objects | yes | Below. |

### `shape`: the disc, slices and hub

| Key | Type | Default | Meaning |
|---|---|---|---|
| `disc` | `"glass-disc"`, `"petals"`, `"orbit"`, `"facets"`, `"dial"`, `"outline"` | required | The shape family, from the artbook's six specimens (p. 27): Ember's glass disc with clock ticks, Petal's separate rounded petals, Orbit's buttons on an orbit, Facet's ring of facets, Analog's dial, Wire's outlines. Version 1's renderer draws `glass-disc` and `petals`; the others draw as the glass disc until they are built. |
| `hub` | `"disc"`, `"ring"` | `"disc"` | The hub drawn filled, or as a ring. Its size is the engine's. |
| `sliceGap` | 0 to 20 | 0 | Drawn gap between slices, in degrees measured at the rim (drawn as a straight gap). The targets keep no gap. |
| `cornerRadius` | 0 to 40 | 0 | Rounding of slice corners. |
| `edgeWidth` | 0 to 8 | 1 | The disc's or slices' edge line. |
| `ticks` | object | none | Clock ticks round the rim (rule 1.17): `count` (0 to 120, required in the object), `majorEvery` (0 to 60), `length` (fraction of the band, 0 to 0.5, default 0.1), `width` (0 to 8, default 1). |
| `aimHandWidth` | 0 to 8 | 0 | The aim hand, a line that follows the pointer to a nub on the rim; 0 for none. |

### `colors`: the tokens

Every token is required, so a theme reads the same in every component.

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

### `texture`: the surface

| Key | Type | Default | Meaning |
|---|---|---|---|
| `material` | `"glass"`, `"matte"`, `"flat"`, `"metal"` | required | Glass is translucent with a sheen; matte is opaque with a grain. |
| `opacity` | 0 to 1 | 1 | Of the surface. |
| `sheen` | 0 to 1 | 0 | Light falling across the surface. |
| `grain` | 0 to 1 | 0 | Strength of `image` over the surface. Needs `image`. |
| `backgroundBlur` | 0 to 1 | 0 | A hint to the host: how much to blur what is behind the pie (the glass). The renderer exposes it; the host applies it (KWin's blur, host layer). |
| `image` | path | none | A texture, tiled across the surface and anchored to the screen so it lies still across slices. |

### `animation`: opening, aiming and closing

`openStyle` is one of `"bloom"` (Ember: out of the hub), `"unfold"` (Petal: one slice after another, clockwise), `"travel"`, `"swing"`, `"sweep"`, `"draw"` (Orbit, Facet, Analog, Wire; drawn as bloom until built). Then one object per effect, **all required**, so every effect is timed explicitly:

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

Each is `{ "duration": 0 to 2000, "easing": ..., "from": 0 to 1 }`, with `easing` one of `linear`, `in-quad`, `out-quad`, `in-out-quad`, `in-cubic`, `out-cubic` (default), `in-out-cubic`, `out-back`; `from` only on `open`, `close` and `submenu`. **Speed settings scale durations** (shell settings list, "Animation speed": Off 0, Faster 0.5, Fast 0.75, Standard 1, Slow 1.5, Slower 2, per effect over an All effects master); Off makes every effect instant, which covers reduced motion. **No timing ever delays input**: the engine has chosen before anything animates.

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

`feedback` maps events to `{ "file", "volume" }`; an event without a sound is silent. Events (case study p. 63): `open` (a pie is summoned), `aim` (the aim crosses into a slice: the tick), `select`, `back`, `cancel`, `submenu`, `detent` (each detent of a dial), `notch` (the pull past the rim locks), `flip`, `notificationArrive`, `notificationFold`, `timepieceDodge`, `timepieceWake`. Unknown events warn and are ignored. `ambiance` is a loop for the Table (rule 1.18), played by the Table, not by the pie.

A theme's `volume` is its own mix, under the person's levels: the shell multiplies it by the All sounds master, the feedback or ambiance volume and the event's own level (shell settings list, "Sound"). The rules that stay fixed (rule 1.18) are the host's: every sound has a visual partner (the theme's `rimFlash` for `aim`, the fill and fold for `select`, the opening for `open`), the shell is silent behind fullscreen apps and in Do not disturb, and it ducks under playing media. Files are WAV in version 1, because the playback path, Qt Multimedia's `QSoundEffect`, plays WAV with no decoder in between (latency measured in `docs/status.md`). Kando's sound themes are the precedent (a file and a volume per event); Kando's pitch ranges are left out because the playback path cannot vary pitch.

## Reading rules and versions

- `format` must be `"org.ticktock.theme"`; `version` must be a whole number from 1. A **newer version is refused whole**, never half read.
- A missing required key, a value out of its range, an unknown enum value, a bad color or an unsafe path refuses the document, with every reason listed.
- **Unknown keys warn and are ignored** (as in the menu format), so a version 1 reader can read a later minor addition safely. Keys that reach into order or behavior are never "unknown": they refuse the document.
- A future version that adds a required key, or changes a meaning, raises `version`.

## Using a theme (renderer, `org.ticktock.themes`)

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

- `Theme` reads a theme through the core's reader and exposes its tokens; `status` is `Ready` or `Error` with `errorString`. A look given a theme that is not ready draws Ember.
- `ThemedLook` is the look: it follows tick-tock-pie-engine's look contract. Name the `Theme` something other than `theme` in the enclosing scope (`theme: theme` binds the property to itself).
- `FeedbackSounds` (`ThemedLook.sounds`) plays the feedback sounds and reports each one through `played()`, also when muted or built without Qt Multimedia.
- `ThemeIcon` draws a freedesktop icon, tinting monochrome icons with a theme color; `TextureFill` paints a theme texture.
- `Theme.ambiance` is `{url, volume}` for the Table to loop.

## The shipped themes

| Theme | Shape | Color | Texture | Motion | Sound | Source |
|---|---|---|---|---|---|---|
| **Ember** (default) | Glass disc with 60 clock ticks, hub, aim hand | Dark glass, one warm amber accent | Smoked glass with a sheen; blur behind | Bloom out of the hub, 280 ms from 55% | Glass ticks as the aim crosses each slice, a soft chime on select; ambiance: a low, warm room tone | Rule 1.17; artbook pp. 27 to 29; motion studies |
| **Petal** (the second theme, the prototype; in the repository for the second-theme test, not shipped in release 1) | Separate rounded petals, gaps between | Light paper, ink labels, burnt-orange accent | Matte paper grain | Petals unfold clockwise, 440 ms | A paper rustle on open, a muted pluck per slice; ambiance: a light breeze through leaves | Artbook pp. 27 and 28 |

The artbook names these looks and describes them in words; the plates carry their exact colors and sizes. Until the plates are read off (see `docs/status.md`, Open points), the **hex values, sizes and the timings marked as guesses are placeholders**, and the **sounds are placeholders** generated by `tools/generate-theme-assets.py` from the artbook's descriptions (the default theme's actual sounds are an open point, case study p. 63).

| Value | Source |
|---|---|
| Ember: open 280 ms from 55%, out-cubic | Sourced: artbook p. 28, motion studies (shown value) |
| Ember: close 220 ms; aim fill 120 / drain 180 ms; rim flash 320 ms; hub label 180 ms | Motion studies, guesses (authored 110, 60/90, 160, 90 ms, shown doubled) |
| Ember: submenu 280 ms from 55% | Guess: the bloom again |
| Ember: zoom 120 ms; aim hand 50 ms | PLACEHOLDER, no source |
| Petal: open 440 ms | Sourced: artbook p. 28 |
| Petal: close 350 ms, from 30% | PLACEHOLDER (Ember's close-to-open ratio) |
| Petal: colors | PLACEHOLDER from the Paper palette's words (p. 29), since Petal's own colors are only on its plate |
| Every hex value, gap, rounding, tick size and volume | PLACEHOLDER |

The other shipped looks in the settings list (Tidepool, Graphite, Paper, Signal) are palettes on Ember's shape (artbook p. 29, "Color alone can carry a theme"); they are color-only themes in this format and come next.

## Open points

Listed with their placeholders in `docs/status.md`. In short: the pack file's format and what a pack may carry beyond this (fonts, icon sets, haptic patterns); whether packs may ever run code; whether the shell follows the Plasma color scheme and accent; the default sounds and their volumes; the plates' exact colors and sizes; the shape families still to draw.
