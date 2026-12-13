# 2026-12-13 app-appearance: Ember reports dark to applications, applied only on a pick

The maintainer's decisions of 2026-12-13:
- "Dark mode shouldn't be enabled at login, but it should be applied and provided to applications when it is configured in settings. Or if the active theme requests it."
- Ember's Plasma theme and Tick-Tock theme should present as a dark theme to applications that follow the system.
- Each keeps its own configured mode.
- Scope: Ember.

**Done**
- **Theme format `appearance`** (optional, version 2 on): `mode` (`dark` / `light`) and `colorScheme`, a KDE color scheme (Breeze's for the mode when left out).
  - Ember: dark, `TickTockEmber`.
  - Version 3 never takes it from Ember.
  - A bad mode or scheme name is refused (version 2); an unknown key only warns.
  - `Theme.appearance` in QML.
- **Look and Sound:**
  - "Ember also sets dark colors for apps" (`[Theme] AppColors`, on by default), shown while a Tick-Tock theme with the key is chosen.
  - On Apply, when the theme choice or the box changed, `LookModule` applies the scheme with `plasma-apply-colorscheme`, or restores the scheme it replaced (`src/host/kcms/look/appappearance.h`).
  - Restoring happens only while Tick-Tock's scheme is still in use; a scheme the person chose since stays. Nothing runs at login or on a load.
- **Dark, explicitly:**
  - `plasma.color_scheme` `emberReadsAsDark` checks the rule the KDE platform theme, the portal and kde-gtk-config share (window background darker than window text) on TickTockEmber and on the Plasma style's colors.
  - `plasma.dark` checks that Qt reports `Qt::ColorScheme::Dark` with Ember applied in a private config under the KDE platform theme. It skips where the platform theme is not installed.
- **Tests:**
  - `core.theme_format` `appearance`.
  - `host.app_appearance`: apply, kept, restore, opt-out, the person's own choice stays, a failure records nothing.
  - `host.settings_module` `appColorsApplyOnAPick`: the box shows, a load applies nothing, a pick applies, the Plasma theme restores.
- **Docs:** `docs/theme-format.md` "appearance" and the version history; `docs/settings-map.md`.

**Open points**
- **Petal** (test theme) declares no appearance; only Ember's dark mode is required now.
- **The portal check** is by the luminance rule, not a running xdg-desktop-portal-kde.
- **Hand check:** pick Ember in Look and Sound with the box on, apply, and check that a GTK app and a portal-following app (e.g. Firefox) turn dark. Switch to the Plasma theme and check the previous colors return.

**Interface needs:** the theme format gains `appearance` (a shared interface, reviewed by tick-tock-shell). The shell's session (its PR) no longer applies the Ember global theme at first login.
