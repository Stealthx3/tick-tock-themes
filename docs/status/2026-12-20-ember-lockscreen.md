# 2026-12-20 ember-lockscreen: what Ember's lock screen takes from here

The maintainer asked for a lock screen for the default theme (2026-12-20). It is in `tick-tock-shell` (branch `feat/ember-lockscreen`, its `docs/lock-screen.md`); this is its part here.

**Done**
- `cmake/EmberLockScreen.cmake`: the login screen's files the lock screen is drawn with, for the shell's build to copy.
- `EmberDial` can be a clock (`time`), with an hour hand.
- `LoginField`: an eye to show the password, every key before the field has it, and where the focus goes. The login screen uses none of it and looks as before.
- `GlobalTheme` in `org.ticktock.themes`: which global theme is in use. Nothing of Plasma's tells QML.
- Test: `plasma.lock_screen_parts`. Docs: `docs/login-screen.md`, "The lock screen".

**Placeholders, for the design:** the clock's size, place and hour hand, the time and date lines, the eye, the dimming over a wallpaper (`Geometry.lock`).

**Merge order:** this first, then the pin in `tick-tock-shell`, then the shell's pull request.

**Seen on the way, not changed:** on the login screen, after Tab to the arrow button, Enter and a wrong password, the focus stays on the button, so the next letters go nowhere until the field is clicked. `LoginField.focusText()` would fix it.
