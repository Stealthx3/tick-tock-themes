# The login screen's size and the display's scale (2026-12-20, branch `feat/startup-dpi`)

The login screen was twice as large on every screen 1440 pixels high or more: the boot splash's rule for its pictures (300 or 600 pixels across) also sized the login, the Plasma splash and the fields, and the display's scale had no part in it.

- **Cause, second part:** on Wayland `Screen.devicePixelRatio` is a whole number, rounded up (2 at 125 %). So at a scale between whole numbers the login's dial did not come at the boot splash's size either.
- **Now:** the login screen and the Plasma splash have the display's own (logical) pixels as their unit (`Geometry.unit`), as everything on the desktop. The boot splash, which knows pixels only, doubles at 1620 instead of 1440, Plymouth's own limit where it has to guess. The login's dial opens at the boot splash's size and takes its own as it moves up. For that the login measures the real scale under the black, where it is not 1.
- **Same size as before:** 1920x1080 and lower at scale 1, and 3840x2160 at scale 2.
- Seen in SDDM's own greeter in a headless KWin, at eight sizes and scales. Tests: `plasma.login_screen` and `plasma.startup_splash` (`theHeightDoesNotChangeThe…`).

## Open points

- A proposal: the maintainer chooses the rule from pictures before this is merged.
- Not seen on real hardware: Plymouth at 1440 high. Where Plymouth takes a small, dense panel less than 1620 high for a scale of 2, its dial is twice what the login opens with.
- After a login on a system where SDDM's scale is not the desktop's, the Plasma splash's dial starts at another size than the login's had ("Apply Plasma Settings" makes them one).

## Interface needs

- tick-tock-shell's lock screen sizes itself with `radiusFor()`: it should take `Geometry.unit` instead.
