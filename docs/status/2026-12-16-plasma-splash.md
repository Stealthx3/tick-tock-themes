# 2026-12-16 plasma-splash: Ember's Plasma splash, and Ember Still

The second part of Ember's startup and theme components (open point 24).

**Done**
- **Ember's splash** (KSplash), from the startup study: the 60-tick dial comes to the middle and fills by start stage. It is in the Ember global theme, whose defaults name it.
- **Tick-Tock Ember Still**, a second global theme: the same, with reduced motion, as an accessibility version. One source, one switch. Either can also be picked alone, as the splash screen.
- Ember's splash keeps still by itself where animations are off in Plasma or in Tick-Tock (`ThemeSettings.animationsOff`, new: `[Animation] AllEffects` is off).
- `startup/dial`: the dial, its numbers (`Geometry.js`) and its backdrop, for the login screen and the boot splash too. `tools/generate-startup-assets.js` makes its pictures.
- Docs: `docs/plasma-theme.md`, "The splash screen", with how to choose it and go back.
- Tests: `plasma.startup_splash` (new), `plasma.global_theme` for both themes. Run in `ksplashqml` itself, in a nested KWin at 1x and 1.25x.

**For the design**
- KSplash quits at the sixth stage, so the full ring is never seen; and a stage can last seconds. The ring goes on slowly while one lasts (PLACEHOLDER).
- The word under the dial is "Tick-Tock" (maintainer, 2026-12-16; the study had "Plasma"), a name that is not translated. It is set in Inter; where Inter is not installed, the desktop's own font shows.

**Still Breeze's:** cursors, the window decoration, the widget style, the lock screen and the logout screen: no source draws them yet. Icons: Ember's app icons are a pull request of their own.

**Next:** the boot splash (Plymouth), then the login screen (SDDM), each as Ember and Ember Still.
