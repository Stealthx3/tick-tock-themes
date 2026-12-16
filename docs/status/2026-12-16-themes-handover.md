# 2026-12-16 themes-handover: where this project stands

For whoever takes over tick-tock-themes after round 31. Newer entries in this folder go before this one.

## What is here
- **The look:** `src/renderer/ThemedLook.qml` draws every pie from a theme (`themes/ember`, and `themes/petal` as the test theme). Format: `docs/theme-format.md`; settings: `docs/settings-map.md`.
- **Sounds:** `FeedbackSounds`, `SoundGate` and two backends: Qt Multimedia, and PipeWire in `src/host/sound-pipewire`.
- **Settings pages:** `src/host/kcms`, how they behave in `docs/settings-conventions.md`.
- **Ember for Plasma:** `plasma/`, described in `docs/plasma-theme.md`. Global themes Ember and Ember Still (reduced motion).
- **Icons:** Ember's own glyphs and app icons (`docs/icons.md`, `docs/app-icons.md`), made by `tools/generate-glyphs.js`. No other project's logo is copied.
- **From power-on to the desktop:** `startup/`. One dial, with its numbers in `startup/dial/Geometry.js`, on three screens: boot splash (`docs/boot-splash.md`), login screen (`docs/login-screen.md`), Plasma splash (`docs/plasma-theme.md`). Their pictures come from `tools/generate-startup-assets.js`.

Installing puts files in place and selects nothing: not the boot splash, the login screen or the global theme.

## Open, for the design (PLACEHOLDER in the code)
- **Boot splash:** where the name and messages are and how large; a question's look; "Keep the computer on".
- **Login screen:** everything but one person, the password and the session; the fade from black (240 ms).
- **Plasma splash:** how the ring goes on while a stage lasts. After a login the screen is black for about two seconds before it, and it has no fade of its own for that.
- **Icons the artbook has not drawn:** listed in `docs/icons.md`.
- **Not drawn at all, so Breeze's:** cursors, window decoration, widget style, lock screen, logout screen.
- **Older questions:** "Open points" in `docs/status.md`, by number.

## Open, for the work
- **The themed list** (artbook p. 60) needs its header, separators, row icons, check marks and shortcuts; that waits for the pie engine's list layout.
- **After a zoom** the look rebuilds once, 11 to 34 ms. Only worth splitting up if somebody sees it (`2026-12-15-zoom-settle.md`).
- **A change of aim** costs 4 to 6 ms.

## Waiting on the maintainer
- Fans of eight show the icon bubble at ordinary size. If that is too much, Ember's `minIconSize` of 24 turns it off there (`2026-12-15-icon-bubble.md`).
- **To check by hand:** GTK and Firefox turn dark with Ember and "dark colors for apps", and back with the Plasma theme; a call or screen share with Tick-Tock's sounds on; the settings pages with Orca.

## Good to know
- **Qt's Canvas** paints in logical pixels, shrinks pictures roughly, and steps at `clip()`. `startup/login/Avatar.qml` shows the way round it. The shell's `scripts/lint-aa.sh` finds the clips.
- **In QML an `id` goes before a property of the same name.** `status` inside an Image was another element's id, and a picture never showed. Write `picture.status`.
- **CI has no fonts,** so texts are wider there. Run a layout test once with an empty fontconfig too.
- **SDDM** has no Qt SVG plugin: its pictures are PNG. `sddm-greeter-qt6 --test-mode` shows a theme without logging out, but without the power buttons.
- **Boot splash and login** are tried in the lab virtual machine from a snapshot, never on the workstation's or the Dell's own boot and login.
- `second_theme` is sensitive to load: where it fails in a parallel run, run it alone before looking further.
