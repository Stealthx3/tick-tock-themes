# 2026-12-20 ember-lockscreen: what Ember's lock screen takes from here

The maintainer asked for a lock screen for the default theme (2026-12-20). It is in `tick-tock-shell` (branch `feat/ember-lockscreen`, its `docs/lock-screen.md`); this is its part here.

**Done**
- `cmake/EmberLockScreen.cmake`: the login screen's files the lock screen is drawn with, for the shell's build to copy.
- `EmberRing`: a ring of seconds with the hour and the minute on its rim; it is also the ring round the picture.
- `LoginField`: an eye to show the password, every key before the field has it, where the focus goes, and how it looks while the password is checked and when it was wrong. The login screen uses none of it and looks as before.
- `GlobalTheme` in `org.ticktock.themes`: which global theme is in use. Nothing of Plasma's tells QML.
- `BusProperty` in `org.ticktock.themes`: one D-Bus property, read without waiting.
- `LastCall` in `org.ticktock.themes`: one D-Bus call from a program that ends right after it (the lock screen tells The Timepiece where it left off).
- Test: `plasma.lock_screen_parts`. Docs: `docs/login-screen.md`, "The lock screen".

**Placeholders, for the design:** all of `Geometry.lock` (from the maintainer's plates of 2026-12-20), and the eye.

**Merge order:** this first, then the pin in `tick-tock-shell`, then the shell's pull request.

**Seen on the way, not changed:** on the login screen, after Tab to the arrow button, Enter and a wrong password, the focus stays on the button, so the next letters go nowhere until the field is clicked. `LoginField.focusText()` would fix it.
