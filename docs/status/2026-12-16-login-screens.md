# 2026-12-16 login-screens: the login follows the screens

Found while looking into a crash of `plasma.login_screen` on Debian 13 (tick-tock-shell#116).

**Fixed: no login after the primary screen went away.** SDDM makes one view for each screen and tells it only once whether it is the primary one. So when the primary screen was unplugged, the other kept showing the backdrop, with nowhere to type a password, on Ubuntu too. Now the theme looks for itself: the login is on the primary screen, and wherever the keyboard's focus is (PLACEHOLDER: the study has one screen).

**The crash is Qt's, not the theme's.** Qt Virtual Keyboard 6.8.2 keeps its `InputContext` by the address of the QML engine and never forgets it. A new engine in the same place gets the deleted object. Gone in 6.8.3; Ubuntu 26.04 has 6.10.2. In the test every screen was a new engine after a deleted one. On Qt before 6.8.3 the test now keeps its engines.

**Open:** on Debian 13 the real login screen can still meet it, when a screen goes away and comes back (docs/login-screen.md). Debian would have to update Qt.

**Test:** `plasma.login_screen` `theLoginFollowsTheScreens`, with two offscreen screens.
