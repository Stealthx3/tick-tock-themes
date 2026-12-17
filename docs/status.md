# Status

Per-PR entries are in docs/status/, newest first by file name.

**Start with `docs/status/2026-12-16-themes-handover.md`**, then the entries after it. The sections below are from before 2026-12-11. All of them are merged, also where the heading still says "in review".

## The list's plate is glass, as the disc (2026-12-10, in review)

The maintainer's decision on #128's open point (2026-12-10): "Make the list glassy too." The classic list's plate takes the pie disc's glass in each theme (the texture's opacity: Ember 0.93, Petal opaque), still as one plate. The plate, its rows' tints, separators and text are drawn opaque into one layer and the glass applies to the layer, so what shows through is the same everywhere on the list: rows and seams add no transparency of their own. Test: `renderer.second_theme` `aListIsItsPlate` now requires every pixel inside the plate to pass the glass's share of the desktop (over black and over white, within 2 of 255 × (1 − glass)), and nothing outside it.

## A list is its plate (2026-12-10, in review)

Live walk shift-list-2 (07c, found by the pie engine session): white dashes behind the Shift+right-click list. Each list row was its own rectangle, filled with the surface at the texture's opacity (Ember 0.93) and edged with `surfaceEdge`; Qt Quick draws no fill under a border, so the 2 px seam where two rows met showed the window behind, and the rows showed it faintly too. Now the list draws one opaque plate (`listPlate-<level>`, the surface at full alpha) with its edge on top; rows draw only the aim or pull tint, a 1 px separator on the plate and the text, and a gap is an empty row of the plate. A pie that turns into a list in place no longer logs TypeErrors from rows that briefly outlive their slice (on main too). Matches the pie engine's rule "A list is its plate" (`docs/looks.md`, with its `listFormDrawsOnlyItsPlate`). Test: `renderer.second_theme` `aListIsItsPlate`, over a black and a white desktop, both themes, a list fresh, right after a pie closed and in place of an open pie, with a disabled row and a gap. Its open point (opaque list, glass disc) was settled: the list is glass too (above).

## A disabled list row keeps the list's plate (2026-12-10, in review)

Live walk shift-list-2 (08, 11: Kate's find bar, the notification pill's list): in the classic list a disabled row dimmed the whole row, plate included, so the window behind showed through. Now the plate stays as an enabled row's and only the row's text takes the theme's `dimmedOpacity` (list rows draw no icon). Test: `renderer.second_theme` `aDisabledRowKeepsTheListsPlate`, a list with disabled rows over a striped desktop, both themes (before the fix a disabled row showed 174 of the stripes' contrast, an enabled row 18).

## The rotating pull: the look turns with the ring (2026-12-10, in review)

With tick-tock-pie-engine#104 (decision 17 refined, the maintainer, 2026-12-10): during a destructive pull the engine turns the newest level's ring so the pulled slice points at the pointer, and gives the turn as the level's `rotation`; slices' angles and `spanStart` include it, the hub does not turn. The look draws a turn at once: its form-change morph keys and blends on angles less the turn (modulo 360). The minor clock ticks turn with the ring, so they do not blink as boundaries pass. Labels and icons are fitted at `center − rotation`, so they keep their size while the ring turns. The hubless plate stays put. Inert while `rotation` is absent or 0. The pull's shake and its reduced-motion pulse stay tick-tock-controls' PLACEHOLDER constants until the motion studies give values; then a theme-format effect (`pullShake`), the pulse derived from `danger`. Test: `renderer.second_theme` `aRotatingPullTurnsTheRingAsOne` (skipped until the pie engine pin includes #104; passes on the Dell against #104, c895d29).

## Crisp cardinal ticks (2026-12-10, in review)

Audit TH-25: a 1 px rim tick at 12, 3, 6 or 9 o'clock landed on a pixel boundary and drew two pixels at half strength, softer than its diagonal neighbours. `crispTick()` moves an exactly vertical or horizontal tick of odd whole-pixel width onto a pixel's middle; others are left as they are. Test: `renderer.second_theme` `cardinalTicksAreCrisp`.

## The Plasma source's icon names (2026-12-10, in review)

Live walk LW-45 (look side): with "The Plasma theme", Home's Music slot showed a folder and Context a ☰. `tt-music` now takes `media-playback-start` first, `tt-context` the overflow mark (`overflow-menu`, as Ember draws it). The newer glyphs gain Plasma names too: `tt-balanced` and `tt-performance` (Plasma's power-profile icons), `tt-saver` (`power-profile-power-saver-symbolic` first), `tt-prevdesk` (`go-previous`), `tt-copyto` (`edit-copy`). Test: `renderer.second_theme` `plasmaNamesAreSensible`.

## A corner fan's hub text keeps to the engine's box (2026-12-10, in review)

XC-1 with tick-tock-pie-engine#95 (the maintainer's decision of 2026-12-08): a corner fan's hub is cut to the quarter on screen, and the engine gives its text a box there (`hubTextWidth`, `hubTextHeight`, about two lines; 36x27 px at 1x). In that box the look draws no hub icon, the name in the lines the box holds (shrinking, then wrapping, then eliding), and the second line only in the room left. Without the box (an older engine) nothing changes. Test: `renderer.second_theme` `aCornerFansHubTextStaysInItsBox` (skipped until the pie engine pin includes #95).
## Look and Sound: hear each sound (2026-12-10, in review)

Audit TH-16: each sound's row on Look and Sound has a play button (`SoundPreview.qml`, loaded by path: no button without Tick-Tock's themes module). It plays the active theme's sound at the page's values before Apply: All sounds x the sound's category volume x its level. `FeedbackSounds.followSettings: false` leaves the saved [Sound] settings out for that; the preview is not gated (it plays in Do not disturb). Test: `host.settings_module` `thePageLoads` (Opening's button plays `open` at the page's quarter).

## second_theme follows the pie engine at main (2026-12-10, in review)

Shell pins round 19 (shell#87): `renderer.second_theme` failed on every leg with every component at main.
- `sameStrokesChooseTheSameItems`: the chain stroke into Apps went a fixed 120 degrees and expected Files; pie engine main lays that pie out differently, so both themes chose Recent (the themes still agreed). The stroke now aims at Files wherever the engine puts it, as the ring case did.
- `theHubOffersHome`: pie engine #80 (LW-14) offers Home on a hub only when the host handles `homeRequested`. The test's stand-in host, and render-state, now handle it as the shell's hosts do.
Checked on the Dell against pie engine main (1d2eead): `second_theme` passes.
## Power-profile glyphs: tt-balanced, tt-performance (2026-12-10, in review)

For the Timepiece's power profiles (its closing list): a gauge with the needle straight up (balanced) and swung right (performance), beside the existing `tt-saver`. PLACEHOLDERS in the artbook's line style (`tools/generate-glyphs.js`). Tests: `renderer.second_theme` `emberIconsResolve` (renders, monochrome), `powerProfilesHaveGlyphs`.

## Pies: forgetting a context pie's slot positions (2026-12-08, in review)

tick-tock-context-pies F-09 (#107): "Forget a context pie's slot positions: Never / After N openings / After N days" on System Settings → Tick-Tock → Pies, for `[ContextMenus] ForgetSlices` (never by default, afterOpenings, afterDays), `ForgetAfterOpenings` (20, 1 to 1000) and `ForgetAfterDays` (30, 1 to 3650), context pies' keys. Each number is editable only in its own mode. Shown when context pies declares the key. Test: `host.settings_pies` `contextMenus`.
## The Table page: one shared Table card (2026-12-08, in review)

tick-tock-table C-01: a "One shared Table card" switch on System Settings → Tick-Tock → The Table, for the Table's `[Table] TableCardShared` (bool, default false: one card per screen; the Table's table.kcfg). Shown only when the Table declares the key. Test: `host.settings_small_modules` `table`.

## Check first: feedback-sound latency (measured 2026-11-29)

**Result: Qt Multimedia's `QSoundEffect` is fast enough, and as fast as driving PipeWire directly, when Qt plays through PipeWire (Qt 6.10 and later; Qt 6.12 in the lab).** In both cases, the delay from an event to its sound leaving the PipeWire graph is decided by the graph's quantum, not by the API: on average about half a quantum, and never more than one. Qt over PulseAudio (`pipewire-pulse`) adds about one more quantum. The theme renderer therefore plays feedback with `QSoundEffect` (renderer layer, Qt only, no new dependency) and does not need its own PipeWire client.

Measured in the lab guest, with no audio device: a headless PipeWire 1.6.12 with a null sink at 48 kHz, in an Arch image with Qt 6.12.1 (`tools/sound-latency`, run by `scripts/lab.sh run 'tools/sound-latency/run-in-lab.sh 40'`). A PipeWire capture stream on the sink's monitor timestamps the first sample of a 10 ms click; the "event" is the moment just before `play()`. 40 trials each, in milliseconds:

| Graph quantum (frames at 48 kHz) | Direct PipeWire stream | `QSoundEffect`, PipeWire backend | `QSoundEffect`, PulseAudio backend |
|---|---|---|---|
| 1024 (21.3 ms, the VM's default) | median 10.1, p95 19.8, max 20.9 | median 10.7, p95 20.1, max 20.8 (2 of 40 plays never sounded) | median 23.2, p95 31.2, max 32.1 |
| 256 (5.3 ms) | median 2.4, p95 4.5, max 5.3 | median 2.5, p95 5.0, max 5.0 | median 3.6, p95 5.7, max 8.1 |
| 64 (1.3 ms) | median 0.7, p95 1.3, max 2.7 | median 0.9, p95 1.0, max 1.9 | median 0.9, p95 0.9, max 1.7 |

Accuracy is about ±1 ms (the capture side's own timing). Findings to carry forward:

- **The quantum matters most.** At PipeWire's usual default of 1024 frames, feedback is up to 21 ms late in the graph alone, before the device adds its own buffer; a quantum of 256 would keep it under about 5 ms. **Decided (maintainer, 2026-11-30): feedback sounds use the session's default quantum; the shell never asks for a smaller one** (Open points 11). The delay at the default quantum is reported as a measurement, not a pass or fail target. Nothing in the shipped code requests a quantum; only the measuring tool (`tools/sound-latency`, not part of the build) forces one on its own private PipeWire to take these readings.
- **Dropped plays:** at quantum 1024, `QSoundEffect` on the PipeWire backend twice in 40 plays produced no sound at all within 250 ms. Not seen at 256 or 64. To recheck on real hardware; if it holds, a fallback to a direct stream is cheap (the tool already has one).
- **Not measured:** the device's own output latency (ALSA period and the DAC), which only real hardware shows; Ubuntu 26.04's Qt (Plasma 6.6 LTS image), whose Qt Multimedia version decides whether it has the PipeWire backend; and the delay from an input event through QML to `play()`. The real-hardware check is on tick-tock-shell's Linux machine checklist (see Interface needs).

## Fix pass: perceptual levels, no self-cut sounds (2026-12-07, in review)

Audit 2026-12-06: TH-08, TH-13.

- **Levels are perceptual (TH-08):** the product of the person's levels (feedback volume, the event's level, a host's `volume`) maps to amplitude on Qt's logarithmic scale, so half a slider is about -16 dB instead of -6 dB, and the lowest steps no longer jump to silence. The theme's own `volume` and the media duck stay gains. The Table's ambiance has the same linear curve (`ambiancelevel.cpp`): theirs.
- **A sound no longer cuts itself off (TH-13):** two voices per event, so one played again while it still rings starts on the idle voice. The look plays one sound per change: opening a pie or a submenu, or going back, is not also heard as a tick for the slice aimed on the new level.
- Tests: `renderer.second_theme` `theTickIsRateLimitedAndFollowsTheSettings` (the log mapping) and `aSubmenuSoundsOnce`.

## Fix pass: format checks, stroke tokens, the no-sound build (2026-12-07, in review)

Audit 2026-12-06: TH-19, TH-22, TH-24 (themes part), TH-28, TH-31; notifications H07.

- **Sound files are checked when a theme loads (TH-19):** a theme's own WAV that is not PCM 16 or 24-bit at 48 kHz is listed in `Theme.warnings` (a warning, not a refusal).
- **A theme that does not load says so (H07):** `ActiveTheme` logs `[Theme] Name=… did not load, so Ember draws` with the reason, and any warnings. Petal is a test theme and is not installed: it loads by its folder (`Name=<checkout>/themes/petal`), not by name.
- **`ThemePalette.hairline` and `edgeWidth` (TH-24):** the theme's `surfaceEdge` and `shape.edgeWidth` for components' edges (the Timepiece's band). The rim alpha and chamfer as tokens stay an open design question.
- **`texture.material` is a label (TH-22):** documented as such; no renderer draws from it.
- **The no-sound build is built and tested in CI (TH-31).**
- **`iconsFitTheirSlices` summons at the window's real bottom edge (TH-28)**, so it passes in a real 1366x768 session.
- Tests: `renderer.second_theme` `soundFilesAreChecked`, `thePaletteCarriesStrokes`.

## Fix pass: one pie swapping for another in place (2026-12-07, in review)

Audit 2026-12-06: context pies F-04, with tick-tock-pie-engine#78. On `closed(Swap)` the look keeps its disc and hub and folds the slices into the hub over 90 ms (the `swap` speed; PLACEHOLDER base, the motion studies' figure), then `closeDone()`. A pie opened with `swappedIn` shows its disc and hub at once, with no bloom, and unfolds its slices from the hub over the same 90 ms. Both are inert on an engine without them. Test: `renderer.second_theme` `aSwapFoldsInPlace` (skipped until the pie engine pin includes #78).

## Look and Sound: All sounds and a volume per category (2026-12-08, in review)

Maintainer's decisions (2026-12-08): an adjustable volume for every kind of sound under an **All sounds** master (audit TH-03's open question), and levels for the three new Ember sounds (TH-17).

- **Schema (`[Sound]`):** `AllSounds`; `PiesVolume`, `ControlsVolume`, `NotificationsVolume`, `TimepieceVolume` beside `AmbianceVolume`; `NotificationFoldLevel`, `TimepieceDodgeLevel`, `TimepieceWakeLevel`. `FeedbackVolume` is still read (it multiplies) but no longer shown.
- **`ThemeSettings.allSounds`** (the Table multiplies its ambiance by it: its `allSounds` placeholder) and **`categoryVolumes`**.
- **`FeedbackSounds.category`:** which volume a player's sounds follow; empty means by event (detent, notch and flips are controls, `notification*` and `timepiece*` their own, the rest pies). The pie look sets "pies". A call may name its own: `play(event, category)` and `tick(category)` beat the player's category, so tick-tock-controls, which plays through the pie look's shared player, passes "controls".
- **Look and Sound:** All sounds, then one row holding Pies, Controls, Notifications, The Timepiece and Ambiance on the Table, then each sound's level (fifteen).
- Tests: `renderer.feedback_sounds` `categoriesAndTheMaster`; the settings page tests (every slider named and distinct).
## Fix pass: a folder theme follows its file (2026-12-07, in review)

Audit 2026-12-06: TH-21. A theme loaded from a folder or installed in `~/.local/share/tick-tock/themes` reloads when its `theme.json` changes on disk (150 ms after the last change, so an editor's write-and-rename is one reload). Themes compiled in are not watched. Test: `renderer.second_theme` `aFolderThemeFollowsItsFile`.
## Fix pass: the list form and render-state (2026-12-07, in review)

Audit 2026-12-06: TH-29, TH-30.

- **The classic list is drawn and tested (TH-29):** `renderer.second_theme` `theListFormIsDrawn` summons the list form (rule 2.41) in Ember and Petal: every row inside the window, the aimed row on the accent, every label inside its row. `render-state --form list` draws it.
- **`render-state --theme <name|folder>`** draws another theme (it reads a private ticktockrc, so it could only draw Ember).
- **render-state opens a fan away from its edge (TH-30):** without `--span-start`, the span follows the edge or corner `--at` is on, as the shell opens it; the default 270 drew a corner fan as a 20 px sliver. Test: `tools.render_state` (edge fans, a corner fan and the list).

## Ember's sounds re-voiced out of 2-5 kHz; three new events (2026-12-08, in review)

Maintainer's decisions (2026-12-08), audit TH-05, TH-06, TH-17.

- **TH-05:** the most repeated sounds keep their main partials out of 2-5 kHz, the ear's most sensitive band, where repeated clicks tire: a body below 2 kHz and air above 5 kHz. Share of power at 2-5 kHz before and after: tick 86 to 1 %, aim 73 to 1 %, back 95 to 0 %, submenu 77 to 0 %, detent 100 to 0 %, open and cancel 75 to 20 %. Every loudness target unchanged.
- **TH-06:** `tools/generate-theme-assets.py` refuses a feedback sound above -9 dBTP true peak (4x oversampled; Petal, a test theme, -1), and checks the 50 ms order: no sound meant to be quieter is more than 3 LU louder over its loudest 50 ms than one meant to be louder. The short sounds got longer, softer decays to meet it (the tick was -6.1 dBTP, the notch -3.6).
- **TH-17:** soft Ember sounds for `notificationFold` (the two-note chime falling, -28), `timepieceDodge` (a low air sweep, -36) and `timepieceWake` (a soft rising glass note, -32); PLACEHOLDER voices and levels. Their per-sound levels come with the Look and Sound volumes.
- To listen to on the Dell's speakers (the checklist's listening item).
- Tests: `core.theme_assets` (true peak, 2-5 kHz share of the repeated sounds, read from the files), `core.theme_format` (the three new events and their records).

## Fix pass: the look (2026-12-07, in review)

Audit 2026-12-06: TH-23; live walk LW-07, LW-23, LW-34, LW-39; context pies F-12.

- **Light themes keep their contrast (TH-23):** the hubless fan's plate and the icon preview pill were a fixed near-black under the theme's label, so Petal's (and a light Plasma scheme's) dark text could not be read. Both are now the theme's surface at 90 %, and a chain node's hairline is the label at 25 % instead of a fixed white.
- **A boundary tick stands alone (LW-07):** no minor tick within half a step of a slice boundary.
- **App icons keep their art (LW-23):** only one-tone gray icons are tinted; a two-tone icon such as Breeze's Konsole was flattened into a silhouette.
- **Grayscale text (LW-34, F-12):** every text the look draws uses distance-field rendering (`textRenderType`, default `Text.QtRendering`): pie surfaces are translucent, where subpixel text fringes. The Timepiece's own texts and the `ticktock` platform theme (in tick-tock-context-pies) are theirs.
- **A half fan's hub text keeps to the visible half (LW-39).**
- Tests: `renderer.second_theme` `hublessFansShowThePlate` (contrast at least 4.5 in Ember and Petal), `boundaryTicksStandAlone`, `appIconsKeepTheirArt`, `textIsGrayscale`, `aFansHubTextSitsInItsVisibleHalf`.
## Fix pass: the settings pages (2026-12-07, in review)

Audit 2026-12-06: TH-14, TH-15, TH-18, TH-20, TH-26, TH-27, TH-32, TH-33; input IN-14; live walk LW-17, LW-40 (Bluetooth).

- **The Timepiece (TH-26):** Icon order is one form row holding its list, so a move no longer breaks Kirigami's FormLayout (140 TypeErrors and a row below the closing note); its arrows get the padding they need to draw, and tooltips. Icon order and Always show list Bluetooth, as the band does (LW-40).
- **Look and Sound:** each sound's slider is named after its sound (TH-14: all eleven were unnamed); the Theme sounds and Do not disturb switches are named for what they switch, not "On" or "Off" (TH-15); the volume and level controls are disabled while Theme sounds is off (TH-18); "Pies follow" names the pack in `[Theme] Name` instead of always "(Ember)" (TH-20).
- **Pies:** the last slice with an item can't be removed (TH-32: Apply saved a pie of eight empty slices); disabled row buttons are drawn faint (TH-33); the preview's look is `inert`, so a screen reader hears one named picture, not eight disabled menu items (TH-27); "Zoom pies, the clock and lists with:" (IN-14).
- **Notifications:** apps muted from the notification pie are listed with a switch, so they can be unmuted (LW-17).
- Still open: the Pies preview draws a slice the engine would dim live (LW-40's second half) only once the preview knows availability; a play button per sound (TH-16).
- Tests: `host.settings_timepiece` `theIconOrderMoves`; `host.settings_module` `thePageLoads` (every slider named, names distinct); `accessible_source_test` (no name from state, every LevelSlider labelled); `host.settings_pies` `aPieKeepsOneSlice` and the inert preview; `host.settings_small_modules` muted apps.
## Fix pass: color tokens for the shell's components (2026-12-07, in review)

Audit 2026-12-06: controls CT-30, notifications NT-21, Timepiece TP-24.

- **A missing `danger` is Ember's** (`#ff5a5a1a`), never an empty color: Petal's pull drew black. Petal now has its own `danger` and `dangerLabel` (the looks spec's Paper palette: fill `rgba(255,90,90,0.14)`, label `#C23B3B`).
- **New optional version 2 tokens**, each with a fallback: `accentFill` (Ember `#f2a516`, the components' lit amber), `attention` (the accent), `callAnswer`, `callDecline`, `callLabel` (the components' values), `peekDisc`, `peekRim`, `peekGlyph`. `ThemePalette` exposes them by the same names; the Plasma source derives the amber and peek tokens from the style. Values are the components' (PLACEHOLDER), since the artbook names one amber only.
- **Interface:** a theme that uses the new keys is refused by builds older than this (version 2 readers refuse unknown keys). Ember uses three of them, compiled in, so nothing outside changes.
- Test: `renderer.second_theme` `everyColorTokenResolves`.
## Fix pass: the sounds themselves (2026-12-07, in review)

Audit 2026-12-06: TH-01, TH-07, TH-09, TH-10, TH-11; notifications NT-25 and Petal's missing `notificationArrive`; the Table's note on Petal's breeze at -13.7 LUFS.

- **Ember's room tone, re-voiced (TH-01):** the first take had 93 % of its power below 150 Hz and was silent on laptop speakers. Now a brown-noise floor high-passed at 45 Hz, a band of noise at 150 to 600 Hz and a soft hum at 110, 165 and 220 Hz: about 50 % of the power above 150 Hz, about 1 % below 30 Hz, still -42 LUFS integrated. Its loop crossfade is equal-power (TH-11); the hum loops by itself. To listen to on the Dell's speakers (the checklist's listening item).
- **No clicks (TH-07, NT-25):** every sound that is not a loop starts on 0 and ends in a 10 ms raised-cosine fade. The select chime and the two-note notification chime ring out (1.6 s and 1.9 s) instead of stopping at -43 dBFS. Every Ember sound keeps its loudness target.
- **Petal at Ember's targets (TH-10):** open -28, aim -30, ambiance -42 integrated (the breeze was -13.7), with `loudness` records and no `volume`s. Petal gains `notificationArrive`, two muted plucks (PLACEHOLDER: the artbook gives Petal no notification sound).
- Test: `core.theme_assets` reads every file a shipped theme names: PCM 16-bit mono 48 kHz, no DC, peak at most -1 dBFS, at most 2 % of the power below 30 Hz, a clean start and tail for non-loops, the loudness record within 0.5 LU, and for the ambiance at least 30 % above 150 Hz.
## Fix pass: look items routed by the pie engine (2026-12-07, in review)

- **One announcement per aim (PE-08's rule):** the look announces when what is aimed changes (the level, the slice, Back or the hub), not when a live line under it changes ("56%", "57%"): that is the pane's `Accessible.description`. `announced(text)` reports each one, for tests.
- **The house only on the home pie (LW-09):** a parent node shows its level's icon, else its letter; the house only when `controller.home`.
- **No node name over a hollow ring's content (LW-49):** the content (a launcher, a thumbnail) carries its own.
- **The hub's second line takes the lines it needs, up to four,** rather than elide at 1x (the pull's "Release early to …", from controls through the pie engine).
- **A label fits inside its petal (Petal at 1x, routed by controls through the pie engine):** a petal is much narrower than its sector, so "Night light" and "Do not disturb" ran past their petals and vanished on a dark backdrop. The fit now measures the petal itself, an ellipse sampled from the theme's outline path (`petalAxes`), and the label shrinks, wraps or elides inside it.
- Tests: `renderer.second_theme` `anAimIsAnnouncedOnce`, `theHouseIsOnlyHome`, `petalLabelsFitTheirPetals`. LW-49 has no test yet (a hollow root in a node chain).
- Still to do: the engine's `nodeLabel*` (tick-tock-pie-engine#87, open).
## Fix pass: settings follow the file too (2026-12-07, in review)

tick-tock-table#99: in one Dell run in two, plasmashell never applied `kwriteconfig6 --notify`'s AmbianceVolume change. `ThemeSettings` followed `[Theme]` and `[Sound]` only through KConfigWatcher's D-Bus `ConfigChanged`, so a lost signal, or a write with no `--notify` (an editor, a sync tool), was never seen. It now also watches `ticktockrc` on disk (100 ms after the last change; a save that replaces the file is watched again) and re-reads; `reload()` emits only on a real change, so a write seen both ways is applied once. Root cause of the lost signal: not reproduced. KConfigWatcher (KF 6) reparses and emits for every ConfigChanged it receives, so the signal itself did not reach plasmashell's match; the file watch covers it whatever the cause. Test: `renderer.feedback_sounds` `aChangeWithoutNotifyLands`.

## Fix pass: Ember's global-theme previews, the previous-desktop glyph (2026-12-07, in review)

- **Ember's own previews (live walk LW-76):** System Settings showed Breeze's screenshot for Ember's global theme. `contents/previews/preview.png` (960x540) and `fullscreenpreview.jpg` (1920x1080) are now Ember's home pie on the artbook plates' backdrop, drawn by `tools/render-state --home --aim 2`, until a screenshot of a real Ember desktop replaces them. Test: `plasma.global_theme` `itsPreviewsAreEmbers`.
- **`tt-prevdesk` (context pies#98, live walk LW-59):** the previous desktop, `tt-nextdesk` mirrored (PLACEHOLDER, not in the artbook; `tools/generate-glyphs.js`). Test: `renderer.second_theme` `previousDesktopMirrorsNext`.

## `tt-copyto`, Copy to… (2026-12-08, in review)

For tick-tock-context-pies' file pie ("Copy to", `copyto_submenu`): `tt-moveto`'s folder with a plus in place of its arrow (PLACEHOLDER, not in the artbook; `tools/generate-glyphs.js`). `tt-prevdesk` is already in (#113). Test: `renderer.second_theme` `emberIconsResolve` (every tt- glyph renders, monochrome) and `copyToIsItsOwnGlyph`.

## Fix pass: the sound gate and the Ambiance volume (2026-12-07, in review)

Audit 2026-12-06, TH-02, TH-03 (the provider part), tick-tock-table T-01, tick-tock-notifications NT-05, context pies F-18.

- **`SoundGate`** (QML singleton, one per process): rule 1.18's quiet times for every `FeedbackSounds`. It follows Do not disturb from tick-tock-notifications and MPRIS players on the session bus; a host that can see windows sets `SoundGate.fullscreen`. Silent in Do not disturb and behind a fullscreen app, ducked to half under playing media (PLACEHOLDER, `DuckLevel`). `FeedbackSounds.gated: false` opts out (a call), `muted` stays the host's override, and the new `silent` says whether it plays.
- **`ThemeSettings.ambianceVolume`** reads `[Sound] AmbianceVolume` (default 1) for the Table.
- **`FeedbackSounds`:** one event plays at most once per 150 ms (`EventGapMs`), so a burst sounds once; with no audio output it tries nothing, and an effect that fails is not tried again until the outputs change.
- Test: `renderer.feedback_sounds` (on a private bus with fake notifications and MPRIS services).

## Slice count badges and the hub's text position (2026-12-04, in review)

`ThemedLook` draws a slice's `badge` (tick-tock-pie-engine#54) as a small accent pill on its rim and adds it to the spoken description, and centers the hub's text at the level's `hubTextX`/`hubTextY` (engine#56) when given. Both are inert until the engine sends those keys; no test until the pin moves.

**Update:** the engine pin is now `c21901e` (child-ring arcs, `hubAimed`, badges, `hubTextX`/`hubTextY`). The hub lights from the engine's `hubAimed`, and its texts and icon come from the engine. Badges and the fan's hub text have tests and were rendered with `render-state`.

## KWin's tiling preview in Ember (2026-12-04, in review)

**Decided (maintainer, 2026-12-04):** the tiling preview is Ember's amber dashed outline: `widgets/translucentbackground.svg` in the Plasma style (the frame KWin's outline draws). Not yet seen in a live KWin session.

## Overview tokens in the theme format (2026-12-04, in review)

**Decided (maintainer, 2026-12-04):** an optional `overview` section (`docs/theme-format.md`), with the values tick-tock-windows measured on the `wov` plates, in Ember. `Theme.overview` in QML. Test: `core.theme_format` `overviewTokens`.

## Child-ring arcs (2026-12-04, in review)

With the engine drawing a child ring as a short arc outside its slice (form `Arc`, tick-tock-pie-engine#51), `ThemedLook` gives the arc no rim or ticks and leaves them on the pie it hangs on, as on plates p. 20 and `desktop-1`. Checked with `render-state` against the engine's branch; no test until the engine merges and the pin moves.

## Artbook walk: render tool, nodes, chevron, status glyphs (2026-12-04, in review)

`tools/render-state` draws a pie state to PNG with Ember (for every walking thread). `ThemedLook`: parent nodes carry their icon or letter, name and a direction dot; a submenu's chevron sits on the rim (rule 2.23); a binding loop is gone. Twelve status glyphs from the artbook's Tray scenes. `ThemePalette.mid` is a hairline, and it gains `danger` and `dangerLabel`.

## Artbook walk, first pass; the hub offers Home (2026-12-04, in review)

`docs/artbook-walk.md`: what was compared, what matches and what was not looked at. Fixed: the pointer on the hub of any pie but home turns the hub amber with the home icon (`hub-home` plate). Test: `renderer.second_theme` `theHubOffersHome`.

## Ember's icons: the artbook's own set (2026-12-04, in review)

The artbook's 132 line icons install to `hicolor` as `tt-<key>` (`docs/icons.md`, generated by `tools/generate-glyphs.js`). Components name them in their menus. Test: `renderer.second_theme` `emberIconsResolve`.

## Typing in a pie; the Plasma style test on newer KSvg (2026-12-04, in review)

The Pies module has "Typing in a pie starts a search" (`[Home] TypeToSearch`, tick-tock-home-search#34). `plasma.style` no longer calls `KSvg::ImageSet::hasColors`, which the Dell's newer KSvg does not have; its color checks cover the same thing.

## Notification speeds in Look and Sound (2026-12-04, in review)

Window tiling and the desktop switch are KWin's own animations: Look and Sound links to Plasma's animation speed (`kcm_animations`; integration session). The declared `[Windows] TilingSpeed` and `DesktopSwitchSpeed` are not shown. `[Notifications] NotificationSpeed` and `RecallSpeed` (tick-tock-notifications#29) are with the other effect speeds. **Fixed:** Look and Sound loaded other components' whole schemas, so its Defaults button would have reset settings it does not show (the Timepiece's placement, the notification hide delay). It now loads only their speed entries, and the component pages leave the speeds alone for the same reason.

## Do not disturb hours and zoom inputs (2026-12-04, in review)

The Notifications module sets `[Notifications] DoNotDisturbHours` ("HH:MM-HH:MM", daily; empty is off; tick-tock-notifications#31). The Pies module sets `[Input] ZoomWheel`, `ZoomPinch` and `ZoomKeys` (tick-tock-input#28; controller triggers are release 2). Each shows only when its owner's schema has it.

## The Table module: the widget overlay's summons (2026-12-04, in review)

The three `[Table] OverlaySummon*` toggles (tick-tock-table#50) are on the Table page. The Table's two new speed keys are not shown: neither effect is animated yet.

## The Timepiece module: size and icon order (2026-12-04, in review)

`[Timepiece] Size` and `IconOrder` (tick-tock-timepiece#68) are on the Timepiece page; the page reorders the status glyphs and keeps tray apps' places. Shown only when the installed schema has them.
## Gaps, fans and folders in pie editing; screen-reader text (2026-12-04, in review)

`ThemedLook` draws nothing in a gap slot and ignores it for screen readers, and uses the engine's `accessibleDescription` and `hubAccessibleDescription` (engine pin `05b9b80`). The Pies editor previews a gap as a gap and a fan as a fan (descriptor `fan`), and can add a folder where the pie accepts them. Tests: `renderer.second_theme` `aGapIsNotDrawn`, `host.settings_pies`.

## System Settings → Tick-Tock → Pies edits every static pie (2026-12-04, in review)

The Pies module lists every installed pie descriptor (`docs/pie-layouts.md`), previews the chosen pie with the real engine and active look, and does Move, Replace, Add, Remove, Undo and per-pie default restore; Apply writes `[Layouts]`. It replaces "Restore the default slices". Placeholders: fans preview as full pies; a gap is an empty disabled slice; folders cannot yet be added from the editor. Test: `host.settings_pies`.

## Pie layouts: one shape for every static pie (2026-12-04, in review)

The maintainer decided that every static pie is edited in System Settings with a preview. `docs/pie-layouts.md` is the shared shape: `[Layouts] <pie id>` entries over a descriptor each owner installs. `pielayout.h` replaces `homelayout.h` (test `core.pie_layout`). Next: the editor with preview in the Pies module; each owner installs its descriptor and reads its key.

## The home pie's layout: the edit mode's model (2026-12-02, in review)

`src/core/homelayout.h` (standard C++, installed with the core) is the model of the home pie's edit mode. The maintainer accepted the mode as a placeholder: aim at a slice to Move, Replace or Remove it, at a gap to Add one, changes apply at once, Undo in the hub, and Context may leave 3 o'clock. tick-tock-home-search hosts it, links the core from its host only, and builds its home menu from the layout, stored as `[Home] Slices` in its schema.
- **Entries** (agreed with home-search): `builtin:<id>`, `app:<desktop id>` (no ".desktop"), `folder:<URL>` (a path becomes a file:// URL), and `empty` (a gap that keeps every other direction). Slot i is the i-th clockwise from 12.
- **Defaults:** the eight builtins in rule 1.5's order; on a phone, the six of the settings list.
- **Edits:** Move swaps, so others keep their places; Remove leaves a gap; Replace and Add touch one slot, with no duplicates and at most 8 slices (6 on a phone); Undo steps back.
- **Protected:** removing or replacing Power actions and Settings is refused (PLACEHOLDER, a question with the integration session); moving them is allowed.
- **Loading:** unknown and repeated entries are dropped with a warning; a list without the protected slices, or with no slice at all, falls back to the default.

Test: `core.home_layout`.

## Settings: System Settings → Tick-Tock → Notifications and → The Table (2026-12-02, in review)

- **Notifications** (`kcm_ticktock_notifications`): the hide delay, with the settings list's eight choices (3 to 30 seconds, 1 minute, until dismissed), and Do not disturb, through tick-tock-notifications' schema. An app's own hide delay (`[Notifications][Applications][<app>] HideDelay`, a subgroup, edited with KConfigGroup; the app's other keys stay). Do not disturb hours have no key yet.
- **The Table** (`kcm_ticktock_table`): a wallpaper for each virtual desktop, through tick-tock-table's schema, with links to KDE's Virtual Desktops and Display Configuration.

Test: `host.settings_small_modules`.

## Settings: System Settings → Tick-Tock → The Timepiece (2026-12-02, in review)

`kcm_ticktock_timepiece`: the Tray pie's settings, which stay as quick controls (maintainer, 2026-12-02, Q8), also in System Settings, through tick-tock-timepiece's schema:
- the placement (rule 4.8's ten) and the drag modifier (Meta or Alt);
- the clock face (rule 4.3's five);
- the status glyphs that always show (rule 4.12; tray apps' keys in the list are kept).

The schema stores these as strings, so the page lists the names, mirroring the Timepiece's `placement.cpp` and `tray.cpp`. Tray app visibility (per-app subgroups) stays in the Timepiece's Configure… window. Order and Size have no keys yet.

Test: `host.settings_timepiece`.

## Settings: System Settings → Tick-Tock → Pies (2026-12-02, in review)

`kcm_ticktock_pies`, the second module:
- **Context menus:** pies, or the classic list in every app (`[ContextMenus] Style`); and, with pies, the apps that keep the classic list (`ListApps`), picked from the installed applications (KService).
- **Pie sizes:** how many pies have a remembered size, and "Forget remembered sizes". `[Pie][Zoom]` is a subgroup, deleted with KConfigGroup on Apply; the rest of `[Pie]` stays.
- **Home pie:** "Restore the default slices" (`[Home] Slices` back to its schema's default, not written), shown once home-search's schema has `Slices`.

The base module gains `resetToDefault(schema, entry)`. Each section shows when its owner's schema is installed. "Edit home pie…" waits for the decision on where the edit mode is entered.

Test: `host.settings_pies`.

## Settings: System Settings → Tick-Tock → Look and Sound (2026-12-02, in review)

**Decided (maintainer, 2026-12-02):** every Tick-Tock setting lives in System Settings modules, in one Tick-Tock category, reusing KDE's own modules where they cover a setting, with the pies as shortcuts. Further answers: modules may write other components' groups through their installed `.kcfg`; release 1's theme is Ember plus any installed global theme (Signal and packs wait); the home pie's edit mode is accepted as a placeholder; Context may leave 3 o'clock; exit check 6.4 leaves out XR, watch, TV, the video pie and Proposed items.

The first module, built in a new host layer (`src/host`, KCMUtils; with `TICKTOCK_BUILD_HOST`):
- **The Tick-Tock category** (`share/systemsettings/categories/settings-ticktock.desktop`, icon PLACEHOLDER).
- **`TickTockSettingsModule`**, the base of every Tick-Tock module. It loads each owner's installed schema with KConfigLoader and hands QML a `KConfigPropertyMap` per schema, so Apply, Defaults and the saved state work as in any KDE module. `[Animation] AllEffects` is written only through themes' schema, even where another schema declares it.
- **Look and Sound** (`kcm_ticktock_look`):
  - which theme the pies follow, with a link to KDE's Global Theme;
  - theme sounds on or off, with a link to KDE's System Sounds;
  - feedback and ambiance volume, and a level per sound;
  - All effects and every installed component's own effect speeds. A component whose schema isn't installed is named in a note.

Test: `host.settings_module` drives the module as System Settings does:
- a change reaches `ticktockrc` only on Apply;
- the shared speed stays themes';
- Defaults restores the schema's values;
- the page loads (`TICKTOCK_THEMES_SNAPSHOT_DIR` saves a picture of it).

Next: the Pies, Input and Accessibility modules, the Home → Settings → Shell entry point (tick-tock-home-search), and the home pie's edit mode.

## Settings: SettingBinding, a ticktockrc key as a control binding (2026-12-02, in review)

`SettingBinding` (QML, `org.ticktock.themes`) is a control binding in tick-tock-controls' by-name shape (`docs/bindings.md`) for one `ticktockrc` key. It works through the owner's installed schema: `schema` (a file name in the kcfg folder), `group` (subgroups as `A][B`) and `key`.
- **From the schema:** type, label, default, range and choices, read with `QXmlStreamReader`. So subgroups and a Double's range work, which KConfigLoader can't do.
- **Value types:**
  - Double and Int: a value in the schema's range. A level from 0 to 1 shows as %, with 20 steps (PLACEHOLDER).
  - Bool: 0 or 1, for a flip slice.
  - Enum: its choice's index, plus `choices`, `choiceLabels`, `currentChoice` and `requestChoice()`.
- **Writes:** with `KConfig::Notify`. Changes from elsewhere are followed through KConfigWatcher.
- **Refused:** a key the schema lacks, or a relative schema path, is unavailable and never written.
- **Without KConfig:** never available.

Test: `settings.binding` (a level, a choice, a switch, a range and a subgroup, and refusals).

## Settings: themes' schema in the kcfg folder (2026-12-02, in review)

`src/renderer/settings/ticktock-themes.kcfg`, installed to the kcfg folder, is the schema of the groups themes owns in `ticktockrc`:
- `[Theme] Source` and `Name`;
- `[Animation] AllEffects` (off to slower, default standard);
- `[Sound] ThemeSounds`, `FeedbackVolume`, `AmbianceVolume`, and one `<Event>Level` per feedback event (the levels are the settings list's guesses, PLACEHOLDER).

The settings pies read schemas at run time with KConfigLoader. KConfigLoader has no subgroups and ignores a Double's `max`, so the levels are plain `[Sound]` keys, and a setting's range will be read from the schema file itself. Test: `settings.schema` (where KConfigGui is installed).

## Settings for every component (plan task 6.3): the settings map (2026-12-02, merged)

`docs/settings-map.md` is the exit check 6.4's checklist: every shell settings list item with its owner, its path today, its `ticktockrc` key and its state.
- **Built:** 13.
- **Missing:** 17, mostly the planned Shell settings pie (Home → Settings → Shell): Look (Theme, Animation speed, Sound), Pies (context menu style and classic list, typing in a pie), Input (overlay summons, zoom inputs), Accessibility.
- **Disabled:** 4 Tray pie slices.
- The rest is by design, not release 1, or waiting on a decision.

The plan (integration session, 2026-12-02): settings are pie-native, as the settings list and plan 5.11 say. Each setting is a control slice bound to its `ticktockrc` key through the owner's installed `.kcfg`. New convention: components install their `.kcfg`. Questions for the maintainer are with the integration session (who writes other groups, what Theme lists in release 1, the home-slice editor, the Shell pie's layout, Context off 3 o'clock, what 6.4 counts).

## A change of form is animated (2026-12-01, in review)

When a level's form, span or slice angles change while it is open (a zoom step near an edge turns a pie into an edge or corner fan, and back), `ThemedLook` animates the change instead of jumping (tick-tock-pie-engine `docs/looks.md`, decided 2026-12-01).
- It blends the drawn levels from what was on screen to the engine's new geometry: each slice keeps its index and swings to its new angle the short way round, with the fan's span, its start and the hub's position.
- The disc, ticks, aim hand and apex plate follow the blend.
- Timing is the theme's `zoom` motion (Ember 240 ms) at the pie's zoom speed (the engine's `ZoomSpeed` covers the form morph). Off is instant.

Test: `renderer.second_theme` `aChangeOfFormIsAnimated`: a pie near the left edge grown until it becomes a fan is drawn midway, then lands on the engine's geometry.

## A spinner on busy slices (2026-12-01, in review)

A busy slice (`slices[].busy`, decision 46: the item is still loading, for example the Wi-Fi list while it scans) shows a spinner where its icon would be, or in place of a text label. The slice is already dimmed by the engine.

**PLACEHOLDER** (integration session, 2026-12-01; no spinner in the artbook or looks spec): a 270° arc in the theme's `tick` color, turning once a second at the All effects speed (`motionScale`). It stands still when the speed is Off. For the artbook request; a theme token follows once one is drawn.

Test: `renderer.second_theme` `busySlicesSpin`.

## Screen readers: the engine's slice convention (2026-12-01, in review)

`ThemedLook` follows tick-tock-pie-engine's `docs/accessibility.md` (decision 12), as `PlaceholderLook` does:
- **The look:** a "Pie menu" `Pane`.
- **Each level:** a `PopupMenu` named after the item that opened it, with its description. Parent nodes, levels folding away and levels drawn by tick-tock-controls are ignored.
- **Each slice and list row:** a `MenuItem` (the Back slice a `Button`, "Back to *level*") with its label and description. It is `selected` and `focused` while aimed, disabled while dimmed, and `checkable` and `checked` for flip slices.
- **The aim:** announced as it changes (`Accessible.announce`), the hub's own text: name, then description.

Test: `renderer.second_theme` `slicesFollowTheAccessibilityConvention`.

## Back from a control, the level blooms again (2026-12-01, merged)

On the engine's `restored()` (a control or reel in the pie's place closed back to the pie, rule 2.7), `ThemedLook` grows the newest level back: the theme's `submenuRegrow`, Ember 200 ms delay then 280 ms (looks spec `effects.submenuBloom`), as the parent does after Back in a chain (tick-tock-pie-engine `docs/looks.md`). Before, the slices only faded back in. Test: `renderer.second_theme` `theLevelReblooms`.

**Lab note, corrected (2026-12-01):** the `sameStrokesChooseTheSameItems` and `hublessFansShowThePlate` failures were not load. The test's config home was a fixed folder in the build tree, and the engine remembers each pie's zoom in `ticktockrc [Pie][Zoom]`: a run that zoomed pies in left them zoomed for the next run. The test now makes a fresh config home for every run (`initTestCase`), its fixed waits between strokes and before measuring the plate are waits for state (the look closed, the submenu open, the bloom over), and both pass with six busy loops on the guest.

## The Theme settings come from ticktockrc (2026-12-01, merged)

`ActiveTheme` now follows `ticktockrc [Theme] Source` and `Name` (`docs/settings-conventions.md`) through a new `ThemeSettings` singleton.
- It reads the file through KConfig and follows changes live with KConfigWatcher.
- `TICKTOCK_THEME_SOURCE`, when set, still wins over `Source` for development. A value that is not a source is ignored.
- Without KConfig nothing is read: the result is Ember from Tick-Tock's own themes.
- Hosts that set `themeSource` or `source` themselves keep working.

Test: `renderer.second_theme` `themeSettingsComeFromTicktockrc`.

## Ember follows the animation speed setting (2026-12-01, merged)

`ThemedLook` takes the pie engine's `speed` (tick-tock-pie-engine#36, `docs/animation-speed.md`) and multiplies each `Theme.animation` duration by its pie effect's factor:
- **opening:** `open`
- **closing:** `close`, `selectFlash`
- **aimHighlight:** `aimFill`, `aimDrain`, `rimFlash`, and the hand's key-stepped `aimHandSwing` and `aimHandFade`
- **hubLabel:** `hubLabel`
- **submenu:** the submenu bloom, link, child ring, fold and regrow
- **zoom:** `zoom`

A flip and the control swap are the controls' effect, so they follow All effects (`motionScale`) until tick-tock-controls names its own key. The hand following the pointer has no speed (shell settings list). Standard is the half-speed look, Ember's durations as they are (maintainer, 2026-12-01). The second-theme test's engine pin moves to `b1918be`. Test: `renderer.second_theme` `lookFollowsTheSpeed`.

## Ember as a Plasma theme: the color scheme (2026-12-01, merged)

**Decided (maintainer, 2026-12-01; decisions 13, 14 and 16):** until the IceTheme receiver is built, the shell uses Plasma's theme system, and this project ships an Ember Plasma Global Theme (color scheme, Plasma style, sound theme, global theme, plus Tick-Tock extras the shell reads). The plan and the package layout are in `docs/plasma-theme.md`. First step: the color scheme **`TickTockEmber`**, generated from `themes/ember/theme.json` at configure time and installed to `share/color-schemes/` (`-DTICKTOCK_THEMES_PLASMA=OFF` leaves it out). Test: `plasma.color_scheme` (KColorScheme reads Ember's tokens in their roles); in the lab's arch-plasma image, `plasma-apply-colorscheme TickTockEmber` applies it. Next: the Plasma style `org.ticktock.ember` with the `ticktock/` extras, the sound theme, the global theme, then the `plasma` source reading the active Plasma style.

## Ember as a Plasma theme: the Plasma style and the Tick-Tock extras (2026-12-01, merged)

The Plasma style **`org.ticktock.ember`** (`docs/plasma-theme.md`, "The Plasma style"): Breeze's SVGs in Ember's colors, exactly as Breeze Dark is built (a `colors` file, `plasmarc` and metadata, no SVGs of its own), so the folder card, widget frames, edit mode and panels in plasmashell take Ember's colors. Inside it, **`ticktock/theme.json`** plus `ticktock/sounds/`: the Tick-Tock extras (decision 16), a version 3 theme with no colors holding Ember's shape, texture, motion and sounds, all generated from `themes/ember/theme.json`. Tests: `plasma.extras`, `plasma.style` (KSvg); in the lab, `plasma-apply-desktoptheme` lists and applies it.

## Ember as a Plasma theme: the sound theme (2026-12-01, merged)

The freedesktop sound theme **`org.ticktock.ember`** (`docs/plasma-theme.md`, "The sound theme"): Ember's sounds under the desktop's event names (notifications, success, login and logout, device and power plugging, the volume step, the bell), inheriting Ocean for everything else. The event mapping is a placeholder (open point 24). A global theme cannot set it; the session's defaults must (Interface needs). Test: `plasma.sound_theme`.

## Ember as a Plasma theme: the global theme (2026-12-01, merged)

The global theme **`org.ticktock.ember.desktop`** (`docs/plasma-theme.md`, "The global theme"): applies the color scheme and the Plasma style together, with Breeze's icons (dark), cursors, widget style, decoration and splash as placeholders, and Breeze's global theme as the fallback for every screen it does not carry. No preview images yet (to take from the Dell once installed). Test: `plasma.global_theme`; in the lab, `plasma-apply-lookandfeel` lists and applies it.

## Ember as a Plasma theme: the plasma source reads the active Plasma style (2026-12-01, merged)

The `plasma` theme source now follows the active Plasma style, not only the palette (decisions 13 and 16; `docs/plasma-theme.md`, "The plasma theme source").
- **Colors:** the style's own `colors` file (KColorScheme, as KSvg reads it), else the application palette.
- **Metrics, motion and sounds:** the style's `ticktock/` extras, else Ember's.
- **New QML API:** the `PlasmaStyle` singleton (replacing `DesktopPalette`: `name`, `extras`, `ownColors`, `backend`, the seven colors, `reload()`) and `Theme.colorOverride`.
- **Dependencies:** KConfig and KColorScheme (frameworks) are optional; without them the source follows the palette as before. Live: `plasmarc` through KConfigWatcher, and palette changes.

Test: `renderer.second_theme` `plasmaStyleGivesColorsAndExtras`.

## A raised token for the Timepiece's core pill (2026-11-30, merged)

Merged as pull requests 14 and 15 (the button change). The Timepiece's core pill is a raised bluish grey over the bands, #1d232e on the plates (pp. 92 and 103, sampled by the Timepiece thread); no Ember token gave it (`ThemePalette.button`, the fill over the surface, comes to about #181b22). Now the color token **`raised`** (optional, read from version 2 documents on): Ember #1d232e, recorded as sampled from the plates and not in the looks spec (for the artbook to confirm); a theme without it gets its `fill` laid over its `surface`; the Plasma source gives the palette's button color. `ThemePalette.raised` exposes it, and **`ThemePalette.button` is now `raised`**: the fill over the surface (#181b22 on #0e1118) left buttons with no visible fill (the notification quick replies, Dell). An optional key, so no version change: older readers warn and ignore it (reading rules). Tests: `core.theme_format` (Ember's value; optional; refused when bad in version 2, Ember's in version 3); `renderer.second_theme` (`ThemePalette.raised` in Ember and in the Plasma source).

## Audio on the Dell: works (2026-11-30, closed)

The maintainer's "no audio" predated the hosts' Ember look. Checked on the Dell (read-only, with an inaudible probe): every host's feedback sounds play through Qt Multimedia (FFmpeg backend) and PipeWire, the Table's and the Timepiece's streams ran while pies were used, and the maintainer hears the whooshes, clicks and chimes at normal volume. **No change to the loudness targets** (integration session, 2026-11-30).

## Corner fans draw their whole disc (2026-11-30, merged)

Merged as pull request 13. **Found on the Dell** (the Table's widget fan): in every corner, the quarter fan's glass disc showed only a triangle along the rim; edge fans were fine. The disc's path runs along the outer arc and back along the inner one, and a first-level fan with a hub has an inner radius of 0. Qt drops an arc of radius 0, so the path closed along the outer arc's chord. For a half fan that chord passes through the center, which hid the bug. Now the path draws an explicit line to the inner arc's start (disc and sheen). The engine's geometry was right. Test: `renderer.second_theme` `fansDrawTheirDisc`: the four corners and two edges; next to the hub the pixels are the disc's. It fails in all four corners without the change, on the software backend and on OpenGL (nested `kwin_wayland --virtual`).

## Theme sources: Tick-Tock or Plasma (2026-11-30, merged)

Merged as pull request 12. **Decided (maintainer, 2026-11-30): "we should set aside the ability to use plasma themes specifically within tick-tock. Eventually, the tick-tock specific theme system will become an IceTheme receiver, but the user should be able to toggle the use of either."**

- **The ThemeSource setting** (`ActiveTheme.themeSource`, `"ticktock"` or `"plasma"`, default `"ticktock"`) picks where the active theme comes from, and switches live. Starting value from `TICKTOCK_THEME_SOURCE` until the shell's settings own it.
- **`plasma`:** the desktop's color scheme and accent, from the application palette (`DesktopPalette`, a new singleton; kept in step with kdeglobals by the KDE platform theme, and followed live; not yet checked in a real Plasma session, where the platform theme sets the palette), as a version 3 theme over Ember: Ember gives shape, texture, motion and sound. No new dependency.
- **The IceTheme seam** (`docs/theme-format.md`, "Theme sources"): every source yields a theme document laid over Ember; `Theme.document` takes a generated one. No IceTheme code yet.
- **Test:** `renderer.second_theme` `themeSourcesSwitchLive`: with a Breeze palette, `plasma` gives Breeze's blue (#3daee9) in the theme and in `ThemePalette`, with Ember's shape, motion and sounds; a changed accent follows live; `ticktock` gives Ember's amber.

## Slice labels fit their slice (2026-11-30, merged)

Merged as pull request 11. **Found by the Timepiece thread** (timepiece pull request 29): in the status pie drawn with Ember, a hubless fan of eight text-only slices up from the bottom edge, the top labels (Volume and Do not disturb) overlapped. A text label was as wide as 1.1 times the slice's band (about 106 px), while each 22.5° slice has about 35 px along the ring. Now every mark (a text label, or the aimed slice's name under its icon) is sized to the room its sector has at the mark: the chord along the ring and the band across it, for its angle. Test: `renderer.second_theme` `labelsDoNotOverlap` (a full ring and the status pie's bottom fan, both themes; it failed before the change); with `TICKTOCK_THEMES_SNAPSHOT_DIR` it saves the frames. Open points 21. **For tick-tock-timepiece:** give the status pie's slices icons (rule 1.13, icon first); text-only labels in its 22.5° slices are elided to a few letters.

## Theme format version 3: every key optional, Ember the default (2026-11-30, merged)

Merged as pull request 10. **Decided (maintainer, 2026-11-30): "For themes, all themeable components should be optional, with a fallback to the ember theme, which is to be the default."**

- **Theme format version 3** (`docs/theme-format.md`, "Ember is the default, and fills every gap"): a version 3 document is laid over Ember key by key. Whatever it leaves out (a section, an effect, one key of an effect, a color, a sound event or one key of it) is Ember's; a malformed value is Ember's with a warning; files it leaves out are played from Ember's folder. Only `format`, `version`, `id` and `name` are required. Behavior keys, a newer version and a bad id or name still refuse the document; unknown keys still warn. No new keys. A version number, as with version 2: a version 2 reader refuses a version 3 document as newer rather than listing what is missing. Versions 1 and 2 read as before (complete documents, malformed values refused).
- **Ember is compiled into the core** (generated from `themes/ember/theme.json`), so every reader has the default; `defaultTheme()` and `defaultThemeJson()` expose it.
- **`ActiveTheme`**: an empty source (the default now), a source that does not load and a refused theme are all Ember; `ActiveTheme.loaded.errorString` says why.
- **Tests:** `core.theme_format` (a one-key theme is Ember with that key; keys come from Ember one by one; malformed values are Ember's with warnings; what is still refused; versions 1 and 2 stay strict); `renderer.second_theme` `aOneKeyThemeRendersAsEmber` (the look draws it with its accent and Ember's sounds from Ember's folder; `ActiveTheme` gives Ember for no source, a broken theme and a missing one).

## Qt Multimedia truly optional (2026-11-30, merged)

Merged as pull request 9. Where Qt Multimedia's development files are missing (the lab's ubuntu-plasma image, Debian), the configure failed: `find_package(Qt6 ... COMPONENTS Multimedia)` marked the whole Qt6 package not found, and `feature_summary` stopped on a "missing required package". Now Qt Multimedia is its own optional package (`find_package(Qt6Multimedia)`), listed by `feature_summary` as optional; without it the build says so and is silent. Checked in the lab: ubuntu-plasma without it, and with it hidden, configures and passes; arch-plasma with it builds with sound and passes.

## Ember on screen: every host's pie in the active theme (2026-11-30, merged)

Branch `active-theme`. **Found on the Dell lab** (Plasma 6.7.5, shell main `593a18b`, themes `7efb88b`): the Table pie's highlights were blue. **Cause: no component passes a look to its `PieView`**, so every pie (the Table, home, context pies and the window pie through them, the Timepiece, notifications) draws with the engine's `PlaceholderLook`, which paints with `SystemPalette` (the desktop's colors: Breeze's blue for the aimed slice and the hub's ring). The themes module is installed there and loads, but nothing used `ThemedLook`. The controls (reels, dials, pulls, the hub pad, the color wheel), the home search overlay, the Timepiece's clock face and the notification beads draw their own surfaces with `SystemPalette` too.

This project's part:

- **`ActiveTheme`** (QML singleton): the one active `Theme` for every host (Ember by default) and its `look`. A host writes `PieView { look: ActiveTheme.look }`.
- **`ThemePalette`**: `SystemPalette`'s colors from the active theme (highlight is the accent, window the surface, text the label, and so on; translucent tokens laid over the surface). A component swaps `SystemPalette { id: palette; ... }` for `ThemePalette { id: themePalette }` and reads `themePalette.<role>`; never the id `palette`, which an item's own `palette` property shadows inside nested components (found by the Timepiece thread). The role mapping is a PLACEHOLDER (Open points 19).
- **Test:** `renderer.second_theme` `hostsGetTheActiveTheme`: a host written that way draws `ThemedLook` in Ember, and its palette is Ember's, also read from inside a delegate.

The per-component changes are in Interface needs ("Components that draw pies").

## Looks spec (artbook edition 5.13): Ember final, theme format version 2, merged

Branch `ember-looks-spec`. The looks spec (tick-tock-shell `docs/design/looks-spec.md` and `.json`, plates pp. 27 to 29; all 51 approved values final on 2026-11-30) is in:

- **Ember** carries the spec's values, each with its source in `docs/theme-format.md` ("The shipped themes"): the glass disc to 1.129 of the radius, slices from 6 px past the hub with 1.4° gaps and their own fill and outline, ticks outside the slices (60 minor, a longer one on each boundary), the hand as an arc on the hub's edge with a notch, the aimed slice's icon with its name below, the shadow, the 3 to 16 px rim flash, the select flash then the close (220 ms to 73%), the bloom, every submenu, control-swap and hand timing, and the 20 px backdrop blur.
- **Every Ember event has a sound** (the spec's eleven), synthesized from its descriptions and mastered to its loudness targets (ITU-R BS.1770; the generator prints what it measured: all on target). Recorded assets only if listening finds the synthesis thin (candidates: the chimes and the room tone).
- **Rule 2.12:** a flip slice turns over like a card about its center line (360 ms), rising glass tap for on, falling for off.
- **The hubless fan's plate** (spec, "Overlay and the hubless fan's plate"): the hub's text on a pill 14 px past the rim on the fan's center line.
- **Back** folds the level left (300 ms) and regrows a chain's parent (200 ms later, 280 ms); links draw on (320 ms); child rings open in 400 ms; a control in the pie's place sends the slices out (180 ms).
- **Theme format version 2** (`docs/theme-format.md`, version history): additive, so every version 1 document reads unchanged; a version number rather than a minor addition because version 1 readers refuse curves and values they do not know. **For tick-tock-shell's review** (a shared interface).
- **Petal** (the test theme) takes the spec's values where it covers Petal: colors, the petal outline, the gap, the 1.12 aimed scale, the grain, the staggered opening.
- **Tests:** `core.theme_format` checks Ember against the spec, that a version 1 document (the old Ember, `tests/data/ember-v1.json`) still reads, and the new value checks; `renderer.second_theme` adds the flip turn and the plate (both themes). Frames of both themes rendered through OpenGL in a nested `kwin_wayland --virtual` and set beside plate p. 27.

## Milestone M6 (themes): theme format, default look and second theme, merged

Merged as tick-tock-themes pull request 2. **Exit check passed in the lab:** the second-theme test (`tick-tock-themes.renderer.second_theme`) shows the same strokes choosing the same items in Ember and in Petal; `docs/theme-format.md` is up for review by tick-tock-shell.

What this project now has:

- **The theme format, version 1** (`docs/theme-format.md`, `src/core/theme.h`): shape, color tokens, texture, animation per effect and feedback and ambiance sounds, plus pack metadata. Nothing in it can name a slice, an order, a direction, a hit size, an action, an input or code; documents carrying such keys are refused at any depth (rule 1.19). Newer versions are refused, unknown keys warn, paths must stay inside the theme folder.
- **The default look, Ember** (rule 1.17): a smoked glass disc with 60 clock ticks, a hub, one warm amber accent, an aim hand that follows the pointer, the rim flash on each crossing, the bloom out of the hub (280 ms from 55%).
- **The second theme, Petal** (artbook pp. 27 and 28; a test theme, not shipped in release 1, see Open points 2): separate rounded petals of matte paper with a grain, a burnt-orange accent, petals unfolding clockwise (440 ms), a paper rustle on open and a muted pluck per slice, a breeze as ambiance. It changes shape, color, texture, animation and sound.
- **The renderer** (`org.ticktock.themes`): `Theme` (loads a theme), `ThemedLook` (the look for the engine's `PieView`, through the geometry and look split), `FeedbackSounds` (plays the theme's sounds with `QSoundEffect`), `ThemeIcon` (icons first, monochrome icons tinted), `TextureFill` (textures).
- **The engine side:** tick-tock-pie-engine pull request 4, *Geometry and look split* (merged): `PieView` hosts a look, the old placeholder becomes `PlaceholderLook`, `PieController.pointer` for the aim hand, and the look contract in its `docs/looks.md`.
- **Menu format version 2** (tick-tock-pie-engine pull request 5): `ThemedLook` leaves reels and controls (and the levels they replace) to tick-tock-controls, shows flip slices' state and plays the `flip` sound on a toggle.
- **Tests:** `core.theme_format` (shipped themes read cleanly and differ in all five; 14 kinds of order or behavior keys refused; versions; paths; ranges) and `renderer.second_theme`: both themes draw a real pie and get real mouse events through a stand-in for tick-tock-input's `PieInputArea`; 72 strokes, 36 in each pie mode (every direction fast during the opening and slow after it, far out to the screen edge, two- and three-level submenus, hover and click, keys, back, zoom in and out, an edge fan, cancel) give identical results, the same feedback events sound with each theme's own files, and each theme's opening ends with every slice drawn in the engine's direction (within 1°). With the engine's controls example (menu format version 2), flips and a dial behave the same in both themes, and the themed look draws neither a control nor the level it replaced.

Checked in the lab (2026-11-29): builds and passes on all three images, arch-plasma-free (no Qt Multimedia: silent build), arch-plasma (Plasma 6.8.3, Qt 6.12) and ubuntu-plasma (6.6 LTS); the installed package works from `tests/consumer`. Frames of both themes were rendered through OpenGL (Mesa) in a nested `kwin_wayland --virtual` and looked at.

## Next

- The Ember Plasma Global Theme (`docs/plasma-theme.md`): the parts are built (color scheme, Plasma style with the Tick-Tock extras, sound theme, global theme); next the global theme's preview images from the Dell and a frame item for components' rectangular surfaces. IceTheme packs wait (decision 14).
- Tidepool, Graphite, Paper and Signal: the remaining shipped looks, color-only themes on Ember's shape (artbook p. 29).
- Theme packs (single file) and the theme receiver; settings for every component; rearranging and replacing slices; Favorites (plan section 5.11).
- The other shape families (Orbit, Facet, Analog, Wire) once they are wanted.

## Open points

Questions the design documents do not answer; each has a marked placeholder in code or data (`PLACEHOLDER` or `GUESS` comments, and the placeholder table in `docs/theme-format.md`).

1. **Closed (artbook edition 5.13):** the plates pp. 27 to 29 and the looks spec give every value; Ember carries them. Three Ember values the spec does not give stay marked: the **label size** (the spec gives icon and name sizes as multiples of it; 14 px read off plate p. 27), the **chain link's color** (the accent at 60 percent, PLACEHOLDER) and the **hub label's timing** (180 ms, the motion studies' guess). The spec's hub sizes (Ember 0.36 of the radius, Petal 0.207) are the engine's to take (Interface needs).
2. **Decided (maintainer, 2026-11-30): release 1 ships Ember only.** Petal stays in the repository as the second-theme test's theme (it proves the format carries a whole other look) but is not shipped: it is neither compiled into the QML module nor installed, and the tests load it from `themes/petal` by folder (`TICKTOCK_SHIPPED_THEMES` in `src/renderer/CMakeLists.txt`). Petal's colors and shape now follow the looks spec.
3. **Closed (looks spec, "Sound (Ember)"):** every Ember event has its sound and loudness target; the files are synthesized from the descriptions and mastered to the targets. Still silent: `notificationFold`, `timepieceDodge` and `timepieceWake`, which the spec gives no sound (it lists `notification` once, used for arrival). Petal's sounds stay placeholders (Petal does not ship).
4. **Closed (looks spec, effects):** every Ember timing is the spec's, except the hub label (see 1). Curves the spec leaves out (the hand's fade, the fold, the control swap) use its ease-out, ease-in and ease-in-out; the fold and a chain node start from the bloom's 55 percent. Petal's close, aim and zoom stay PLACEHOLDERs (not per theme in the spec; Petal does not ship).
5. **Theme packs:** the single-file format, and whether packs also carry fonts, icon sets and haptic patterns (decision log "Theme packs"). Version 1 assumes **packs cannot run code: data and assets only** (an open row of the decision log); the format has no way to carry code.
6. **Closed. Decided (maintainer, 2026-11-30): the user can switch between Tick-Tock's themes and the Plasma color scheme and accent** (the ThemeSource setting, "Theme sources"). The mapping and the Plasma style's metrics are open point 22; Plasma-drawn surfaces inside plasmashell are open point 23.
7. **Icons:** monochrome icons are tinted with the theme's label color (an interpretation of how Plasma recolors Breeze's symbolic icons); full-color icons keep their colors. Kirigami's `Icon` could replace `ThemeIcon` once the renderer takes KDE Frameworks.
8. **Glass blur behind the pie:** Ember's is 20 px (`texture.backdropBlur`, `ThemedLook.backdropBlur`), for the host to apply with KWin's blur; not applied yet, the pie's host is open (tick-tock-pie-engine open point 10).
9. **Shape families not drawn yet** (Orbit, Facet, Analog, Wire): the format names them; the look draws them as the glass disc.
10. **Closed:** a hubless fan draws the spec's plate (fill as drawn; outline, name and line of metadata in the theme's accent and label, which are exactly the plate's colors in Ember); no hub and no hand (The Timepiece's widget is there). "14 px outside the rim" is read as outside the drawn disc's rim (Ember's 1.129). The plate's sizes follow the pie's zoom.
11. **Closed. Decided (maintainer, 2026-11-30): feedback sounds use the session's default PipeWire quantum**; the shell never requests a smaller one. Measured at the lab's default (1024 frames): `QSoundEffect` median 10.7 ms, max 20.8 ms in the graph (see "Check first"). The real-hardware delay is reported the same way, as a measurement without a pass or fail threshold.
12. **Closed (rule 2.12):** a flip slice turns over like a card about its center line (format version 2's `flip` effect; Ember 360 ms, ease-in-out); the new state shows from the halfway point. Its on state is the accent fill, an aimed flip shows the rim flash band. Ember plays a rising glass tap for on and a falling one for off.
13. **Closed (looks spec):** a dimmed slice shows at 34 percent (`shape.dimmedOpacity`). The spec's dim layer (the disc's color at 66 percent laid over the slice) is drawn as the slice's opacity: the same result over the disc.
14. Technical note: `ShapePath.fillItem` (Qt 6.8+) drew nothing in the lab, neither on the software backend nor on OpenGL, so textures are painted by `TextureFill` (QPainter), which works on every backend.
15. Placeholder names chosen at M0 by the integration session, not by a design document: CMake package `TickTockThemes`, targets `TickTock::ThemesCore`, QML URI `org.ticktock.themes`. To confirm or rename before other projects depend on them.
16. Toolchain minimums (CMake 3.24, Qt 6.8, KDE Frameworks 6.13) are the lowest that Debian 13 brings; whether release 1 needs lower or higher ones follows from the 6.6 LTS question (plan section 10).
17. **Destructive slices:** the spec's `danger` colors are drawn on pull slices (menu format version 2, rule 2.14), the only destructive slices the menu model marks. An interpretation; a `danger` flag on any slice would be a menu format question.
18. **Haptics:** the spec's rim flash carries a 240 ms haptic pulse and the notch sound comes with a haptic click. Haptics are not in the theme format (decision log "Theme packs": whether packs carry haptic patterns); for the input or haptics owner.
19. **`ThemePalette`'s mapping** (Ember: highlight `accent`, highlightedText `accentLabel`, window `surface`, windowText and text and buttonText `label`, base `hub`, button `raised`, mid `hubEdge` over the surface, placeholderText `labelMuted`, link `accent`: text links, since 2026-12-16, `docs/status/2026-12-16-link-color.md`): an interim bridge so components still drawn in palette colors show the theme, not the desktop's accent. Each component's own look (reels, dials, the clock face, beads, the search overlay) is for the artbook to draw and this project to carry as theme tokens; the mapping is not that design.
20. **Decided (maintainer, 2026-11-30): every themeable part is optional, with a fallback to Ember, the default.** Theme format version 3 does it key by key; a malformed value falls back with a warning (see "Theme format version 3" above).
21. **Text labels in narrow slices:** a text-only slice in a 22.5° slice (an eight-slice fan) has about 26 to 35 px for its label, so a label like "Do not disturb" wraps or elides. Labels no longer overlap, but how text should fit a narrow slice (smaller text, text along the radius, the label outside the rim) is not in the artbook; for the artbook request. Icons fit (rule 1.13, icon first: Ember's icon is about 34 px), so pies with narrow slices should carry icons.
22. **The Plasma source's mapping and metrics:** which palette color plays which token (window for the surface, highlight for the accent, the window text at Ember's alphas for edges, fills and ticks) is an interpretation, and the Plasma style's metrics (sizes, corner radii, line widths) are not used. For the artbook request: how a pie looks in the user's Plasma theme. **Decided (maintainer, 2026-11-30):** the user can switch between Tick-Tock's themes and Plasma's (see "Theme sources").
23. **Superseded (maintainer, 2026-12-01, decision 13): none of A to D.** Ember becomes a Plasma Global Theme that applies session-wide (see "Ember as a Plasma theme"). The audit below stays for reference. **Breeze surfaces inside plasmashell.** Under Ember, every pie and Tick-Tock surface draws in the active theme (`ActiveTheme`, `ThemePalette`). A few surfaces in plasmashell are drawn by Plasma itself and follow the user's Plasma look instead (audit on the Dell, 2026-11-30):
    - **The folder card** (a stock Plasma folder-view applet), **widget frames** and plasmashell's own configuration and edit-mode screens: Plasma components, colored by the **Plasma desktop theme** (its colors file, `plasmarc` `[Theme] name`, Breeze by default) and Kirigami's colors.
    - **Rename fields and other Qt Quick Controls** in plasmashell: the **application palette**, which the KDE platform theme fills from the **color scheme in kdeglobals** (the session's `ticktock` platform theme forwards it unchanged).
    - **Right-click menus:** Qt apps' context menus already open as context pies (tick-tock-context-pies' platform theme bridge), so they are themed; a menu that still opens as a list follows the palette.

    Options:
    - **A. Leave them in the user's Plasma look.** No work; the folder card and widgets look like the user's other KDE apps, not like Ember.
    - **B. Ship an Ember Plasma color scheme as the Tick-Tock session's default** (a default kdeglobals in the session's config directories). Everything matches, but **every KDE app in the session changes color too** (Dolphin, System Settings), which the user did not choose; a user's own scheme still wins.
    - **C. Theme plasmashell only:** ship a **Plasma desktop theme "Tick-Tock"** (Breeze's SVGs with a colors file generated from the active theme's tokens by tick-tock-themes) as the session's default desktop theme, and have the session's platform theme give **plasmashell's process alone** the active theme's palette (the `ThemePalette` mapping). Ordinary apps keep the user's scheme; the folder card, widget frames, rename fields and edit mode match Ember. Costs: a generated desktop theme to install and keep in step, and a palette override in the platform theme bridge (tick-tock-context-pies and tick-tock-shell).
    - **D. Rebuild those surfaces in Tick-Tock's own QML** (a Tick-Tock folder card): the most consistent, the most work, and it gives up stock Plasma widgets.

    **Recommendation: C, following the ThemeSource setting.** With `ticktock` (the default), plasmashell's Plasma-drawn surfaces take the active theme through the generated desktop theme and the palette override; with `plasma`, nothing is overridden and they follow the user's Plasma look, exactly as the pies do. Ordinary apps are never recolored (unlike B). Owners: tick-tock-themes (generate the desktop theme's colors from the tokens), tick-tock-shell (install it and make it the session default), tick-tock-context-pies (the palette override for plasmashell in its platform theme bridge). Until decided, they stay Breeze (A).

24. **Ember in Plasma's terms (placeholders):** which Ember token plays which color scheme role (`docs/plasma-theme.md`, "The color scheme"; positive and neutral text and the color effects are Breeze Dark's); the shapes of rectangular surfaces (corner radii, frame edges, glass), which are Breeze's until the artbook draws them; and which Ember sound plays for which freedesktop event (`docs/plasma-theme.md`, "The sound theme"). For the artbook request.
25. **Table looks wanted as theme tokens (tick-tock-table, 2026-12-01; all PLACEHOLDERs there until the artbook draws them):**
    - **The clock-dial wallpaper (rule 5.4):** the gradient's top and bottom colors at night and at day (the Table mixes them by the hour), the ring's and the marks' color and opacity, and the hand's opacity. The hand's color is Plasma's highlight (decision 44).
    - **The strip of desktop previews (rule 5.8):** the preview's fill, its plain and aimed outlines, and the window outlines inside it.
    - **The ambiance fades (decision 39):** fade-out and fade-in durations, 400 and 1500 ms in the Table today. These are motion tokens.

    These would be new optional keys (a theme format change, reviewed by tick-tock-shell), added once the artbook gives the values. For the artbook request.
26. **Looks the artbook does not give (artbook walk, 2026-12-04):** a night light glyph and a Bluetooth-off glyph; colors for the call buttons (tick-tock-notifications uses #2f7d57 and #8c2f2f as PLACEHOLDERs); tokens for the window overview. For the artbook request.

## Interface needs

- **tick-tock-shell, the Theme settings page:** writes `ticktockrc [Theme] Name` (empty is Ember) and `Source` (`ticktock` or `plasma`) with `KConfig::Notify`; every `ActiveTheme` follows them live.
- **tick-tock-shell, session defaults (decision 14):** install the Ember Plasma packages (this project's install) and make `org.ticktock.ember.desktop` the session's default global theme once it lands; set `kdeglobals [Sounds] Theme=org.ticktock.ember` there too, since a global theme cannot. Recommended: ThemeSource defaults to `plasma` once the Plasma source reads the active Plasma style.
- **tick-tock-timepiece:** draw the core pill with `themePalette.raised` in place of its `coreColor` placeholder (#1d232e, the same value in Ember); available since pull request 14.
- **tick-tock-pie-engine, metrics:** the looks spec draws Ember's hub at 0.36 of the pie's radius (Petal 0.207, Orbit 0.186, Facet 0.333, Analog 0.077, Wire 0.293) and Ember's pie at R 140 in a 400 px specimen; the engine's placeholder hub is 48 px on a 150 px radius (0.32). Hub and radius are the engine's (rule 1.19), so the themed look follows the engine; whether the engine takes 0.36 is the engine's call.
- **tick-tock-controls:** the theme now times the control swap (`controlSlicesOut`, `controlIn`, `controlBackOrbit`) and carries the `detent` (a dial's step) and `notch` (a detent stop, the pull's notch) sounds; `Theme.animation` and `Theme.sounds` carry them for the controls to use. The themed look sends the pie's slices out when a control opens in its place.
- **tick-tock-pie-engine:** the geometry and look split (pull request 4, merged) is what `ThemedLook` builds on; the second-theme test pins the engine's main at `b1918be` (`cmake/pie-engine.cmake`: pull request 36, the animation speed handed to looks). Pull request 3's hubless drawing lives in `PlaceholderLook.qml`.
- **Done:** tick-tock-shell installs Qt Multimedia in CI (shell pull request 28), so the integration build plays feedback sounds.
- **Done:** every component that draws a pie sets `look: ActiveTheme.look`, and the surfaces drawn in palette colors use `ThemePalette { id: themePalette }` (never the id `palette`).
- **tick-tock-table:** plays `Theme.ambiance` (a loop with its volume) on the Table.
- **tick-tock-shell, Linux machine checklist:** on real hardware with a sound card, measure the feedback delay end to end (input event to sound at the speaker, for example with a microphone at the speaker and the click of a key), at the session's default quantum (reported as a measurement, not a pass or fail; the shell does not change the quantum, Open points 11); check whether `QSoundEffect` drops plays at quantum 1024 as it did twice in the lab; look at Ember and Petal on a real GPU at 100% and 200% scale; listen to Ember's eleven sounds on real speakers.

## The close is reported to the host (2026-12-04, in review)

`ThemedLook` declares `closeMs` and `closeDone()` for tick-tock-pie-engine pull request 57, so hosts keep the surface up until the close has played. The engine pin is now `e0f7397`, which includes it; the test checks that `PieView` waits for the look.

## A pulled destructive slice stays red (2026-12-04, in review)

An aimed pull slice (such as the notification pie's Dismiss) is a stronger red, no longer the accent, and `ThemePalette.danger` is the solid danger hue that tick-tock-controls' pull view draws with. PLACEHOLDER: the aimed strength (35%) is the pull view's own starting alpha; no theme token or rule gives it.

## No names under icons; icons fit their slices (2026-12-04, in review)

Maintainer decision: the aimed slice no longer shows its name under its icon (the hub does); text labels stay for slices without an icon. Each icon is the theme's size or the largest that fits its slice. For the artbook: the plates showing a name under the aimed icon are superseded.

## A preview pill for too-small icons (2026-12-04, in review)

Maintainer decision: when the aimed slice's icon is drawn below `shape.minIconSize` (16), a pill just outside the rim shows it at `shape.previewIconSize` (28). `ThemedLook` decides from the size it draws and places the pill from its own rim, not the engine's `previewX`/`previewY`. A hubless fan's name pill moves out to make room. PLACEHOLDER: the artbook draws no such pill; it takes the name pill's style.

## The tick, and the sound settings applied (2026-12-04, in review)

Maintainer request: a light, sports-watch ratchet where the motion studies have a haptic tick. New event `tick` (`themes/ember/sounds/ratchet-tick.wav`, -34 LUFS, from `tools/generate-theme-assets.py`); `ThemedLook` plays it at each aim crossing in place of `aim`; `FeedbackSounds.tick()` is the call for controls' detents. Found on the way: nothing applied `[Sound]` (master, per-event levels, ThemeSounds none), so those settings had no effect; `FeedbackSounds` now applies them itself. For the maintainer: the tick replaces the glass aim tick; `AimLevel` has no slider now.

## A clock fan reaches under the clock (2026-12-04, in review)

Maintainer requirement. With `levels[].anchorRadius` (tick-tock-pie-engine pull request 64) and `innerRadius` 0, the slices fill from the apex; icons, labels and ticks measure the band from the widget's edge. `render-state --anchor <px>` draws the widget.

## The icon preview goes by on-screen pixels (2026-12-04, in review)

It compared the icon with `minIconSize × zoom`, so a large pie could preview and a small one not. Now: the on-screen side against 16 px, and a 28 px preview, neither zoomed.

## The reel keeps the tick ring (2026-12-04, in review)

Reel levels get Ember's band, rim and 60 ticks round the level's radius (tick-tock-controls draws the reel, and its hub, inside it).

## Labels in a fan under the clock (2026-12-04, in review)

Text labels take the largest size that fits on one line, or two broken between words, down to 8 px, then elide. Long single words still elide in the narrow end slices and at small zooms.

## Plasma's icons with the "plasma" source (2026-12-04, in review)

With `[Theme] Source plasma`, `ThemeIcon` draws the Plasma icon theme's icon for a `tt-` name (`src/renderer/iconsource.cpp`: candidates in order), the glyph where none is there (in Breeze: only `tt-bluetooth-off`); it switches live. Everything that draws through `ThemeIcon` gets it. The name choices are a PLACEHOLDER mapping.

## A layout per form: Full pie, Fan, Half-fan (2026-12-04, in review; shared interface)

`[Layouts] <pie>`, `<pie>@fan`, `<pie>@corner`; descriptor `layoutFan`, `layoutCorner` (docs/pie-layouts.md, "Forms"). Pies has a tab for each. Owners and the pie engine's hosts still read only `<pie>`.

## Ember's widget card (2026-12-04, in review)

The Plasma style has its own `widgets/background.svg`. Open: a widget with a translucent background hint would get `widgets/translucentbackground.svg`, which Ember uses for KWin's dashed outline.

## The hub's name and the submenu chevrons (2026-12-04, in review)

- The hub shows the aimed slice's icon (about 40 % of the hub) above its name wherever it resolves (maintainer, later the same day). The name shrinks, then wraps.
- Submenu chevrons moved onto the rim, drawn wide.

## The person's icon for each slice (2026-12-04, in review; shared interface)

`[Icons][<pie>] <item id or entry>=<name or path>` (docs/pie-layouts.md). Pies has Change icon and Reset icon per slice (KIconThemes' IconDialog, runtime package `qml6-module-org-kde-iconthemes` or its distribution's name). `ThemeIcon` draws files. Owners apply it through the pie engine. A `tt-` name chosen by hand is still remapped under the plasma source.

`render-state` also takes a pie descriptor (home-search's `home.json`) and draws its default layout for `--form`; use that for the home pie (rule 1.5 order). It has no submenus, so no chevrons.

## Anti-aliasing sweep (2026-12-05, in review)

Maintainer: "apply anti-aliasing to all components of the shell." Every look Rectangle is `antialiasing: true` (the hub, badge and preview pill are scaled; the v1 hand is rotated); every Shape was already on CurveRenderer; the translucent layers (`layer.samples: 4`) are `layer.smooth`. `ThemeIcon` is smooth, mipmapped and paints with smooth pixmap transform, so aimed (grown) and blooming (shrunk) icons stay clean. No window-wide MSAA. Checked on the Dell in a nested `kwin_wayland` (GPU): the `ember-aimed` and `petal-aimed` snapshots show no jagged edges. ThemePalette draws nothing; the KCM previews are PieView with this look, so they are covered.
## Submenu chevron back beside the icon (2026-12-05, in review)

Maintainer decision (rule 2.23, shell#60): "The sub-menu chevrons work better when sharing space with the slice logos like before." Reverses the rim chevron of #85.

- A submenu slice's small chevron sits beside its mark on the outward side, inside the slice. `mark.cell` is the room it takes: the mark moves inward by half, and the icon fit (`largestSquare`) and the label room (`band`) count it, so narrow slices shrink the icon rather than clip the pair. The chevron is a child of the mark, so it grows with the aimed icon. The preview pill is unchanged.
- The rim chevrons are gone. Test `chevronSharesTheSlice`.
- The engine's `PlaceholderLook` draws no rim chevron (only a " ›" in its label text): no change needed there.
- Renders: `Mockups/desktop-plate/chevrons.png` (ring) and `chevrons-fan.png` (half fan).

Refinement (maintainer, 2026-12-05): "Make the chevrons equally spaced between the icon and the inner edge of the tick ring." The chevron now sits midway between the mark's outer edge and the tick ring's inner edge (`radius + ticks.band.from`; the slice's rim where there is no tick ring), along the centre line, equal gaps at every zoom and form. `mark.reserve` makes the icon fit leave room for the chevron and two minimum gaps (`minGap`), so a tight slice shrinks its icon. The mark no longer moves inward.

## slicesContentHidden (2026-12-05, in review)

`ThemedLook.slicesContentHidden` (bound from PieView, pie-engine#71): while true, the hub's icon and texts are hidden too (its disc and rim stay), and the slices' icons, labels, chevrons, spinners, badges, the preview pill and list-row text are hidden; the disc, slice borders, rim and ticks keep drawing. For the pie-to-search morph. Test `slicesContentCanBeHidden` (marks and chevron; the badge, pill and list text use the same flag).

## Walk findings: hub date, Pies rows, glass (2026-12-05, in review)

1. The hub's second line (the status pie's date) fits like the name: shrink, then two lines, then elide (`hubSub`; test `hubSecondLineFits`; render checked: "Saturday 5 December" shows in full at zoom 1).
2. Pies KCM slice rows: the list column fills what the preview leaves and may shrink; the name elides first; the six icon buttons are compact with tooltips (not run in System Settings at 670 px; layout only).
3. Ember's glass: `texture.opacity` 0.84 to 0.93, so a pie reads dark over a bright widget. This departs from the artbook's 0.84 (recorded in docs/theme-format.md); route to the artbook if the maintainer wants it fixed there. The backdrop blur (20) stays; KWin applies it where the blur effect is on.

## Walk values and a steadier second-theme test (2026-12-06, in review)

Parent nodes now take the mode-node plate's values (read from the artbook generator): eight dots, the way taken in the accent. Notification call-button colours and the App actions glyph are not in the generator or plates: placeholders, listed in `docs/artbook-walk.md`. `second_theme` waits on state (the look exists and is settled, a toggle was counted, the control is active, what is drawn agrees with the engine), not on time: it passes alone and with six busy loops on the Dell.
## Phase 7 (2026-12-06)

- 7.1: settings pages audited and named for AT-SPI (PR 96, `docs/accessibility.md`). Hand check: Orca through each page.
- 7.5/7.6: `docs/exit-check.md` (nothing fails); artbook-walk rows closed (nodes' size and tick dots, notification call-button colours and the App actions glyph still differ: they wait on values from the plates / the engine). Interface: `shape.clockShadow` {blur, offsetY} for the Timepiece (timepiece#101) to read from `ActiveTheme.theme.shape`.
- 7.2: not a process of this repository.
