# 2026-12-16 login-screen: Ember for SDDM

The fourth part of Ember's startup and theme components (open point 24).

**Done**
- **Two SDDM themes** (Qt 6), Tick-Tock Ember and Tick-Tock Ember Still (reduced motion), from one source, with the name and version of their global theme. `docs/login-screen.md` says how to choose one and go back. Installing selects nothing.
- A short fade from black first (maintainer, 2026-12-16), because the screen is black while SDDM starts; its length is a placeholder.
- The study's opening and layout; and what a login screen needs besides: several people, a typed name, messages, sessions, layouts, an on-screen keyboard, suspend, restart and shut down.
- The backdrop is the boot splash's own picture now, in the Plasma splash too, instead of an SVG: SDDM runs without Qt's SVG plugin.
- Test: `plasma.login_screen` (new). Run in SDDM's greeter at 800x600 to 3840x2160, and in real boots of a Debian 13 virtual machine: boot splash, a wrong password, the right one, Plasma splash.

**Placeholders, for the design:** everything the study does not draw (docs, "What it does").

**For the design:** between the boot splash and the login screen, and between that and the Plasma splash, the screen is black for about two seconds (SDDM and the session start their display servers). No theme can fill that. The Plasma splash still appears at once.

**Limits**
- A global theme cannot choose a login screen, so it is one step of its own in System Settings.
- plasma-login-manager has no themes: Ember's login screen cannot run there.

**Still Breeze's:** cursors, the window decoration, the widget style, the lock screen and the logout screen: no source draws them yet.

**Needed from the package (`tick-tock-shell`):** recommend SDDM's Qt 6 greeter, Inter and `qml6-module-qtquick-virtualkeyboard`.
