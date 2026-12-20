# The login screen's size and the display's scale (2026-12-20, branch `feat/startup-dpi`)

The login screen was twice as large on every screen 1440 pixels high or more: the boot splash's rule for its pictures (300 or 600 pixels across) also sized the login, the Plasma splash and the fields, and the display's scale had no part in it.

- **Cause, second part:** on Wayland `Screen.devicePixelRatio` is a whole number, rounded up (2 at 125 %). So at a scale between whole numbers the login's dial did not come at the boot splash's size either.
- **Now, the maintainer's choice:** where the display has a scale, that decides, as for everything on the desktop; at a scale of 1 all of it is a share of the screen's height, 1 at 1080 and no smaller than at 720. One function for the login screen, the Plasma splash and the lock screen: `unitFor(height, scale)` in `startup/dial/Geometry.js`.
- **The boot splash** knows pixels only and takes the share of the height (`bootUnitFor`), with its larger pictures made smaller between 1080 and 2160. The login's dial opens at that size and goes to its own as it moves up. For that the login measures the real scale under the black (`DisplayScale.qml`).
- **Same size as before:** 1920x1080 at scale 1, and 3840x2160 at scales 1 and 2.
- Seen in SDDM's own greeter in a headless KWin, and the boot splash in Plymouth itself (its X11 window) from 800x600 to 3840x2160. Tests: `plasma.login_screen` (`theSize`), `plasma.startup_splash` (`theDialIsAShareOfTheHeight`).

## Open points

- Not seen on real hardware. Where Plymouth takes a small, dense panel for a scale of 2 it tells the script half the height and doubles the result: between 720 and 1080 of those lines that is the same size, on lower ones the dial is larger than the login's first one.
- After a login on a system where SDDM's scale is not the desktop's, the Plasma splash's dial starts at another size than the login's had ("Apply Plasma Settings" makes them one).

## Interface needs

- tick-tock-shell's lock screen used `radiusFor()`, which is gone: `Geometry.unitFor(height, Screen.devicePixelRatio)`.
