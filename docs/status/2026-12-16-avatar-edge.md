# 2026-12-16 avatar-edge: a smooth edge for the login screen's photos

`tick-tock-shell`'s anti-aliasing lint (`scripts/lint-aa.sh`) stopped at `startup/login/Avatar.qml`: a person's photo was cut round with a Canvas `clip()`, which leaves steps.

**Done**
- The circle is filled first and the photo drawn only where it is (`source-in`), so the edge is the circle's own smooth one.
- The photo itself is smooth too. It was shrunk from its full size without smoothing, and at fractional scales painted in logical pixels and stretched. Now it is loaded and painted as large as its device pixels.
- Test: `plasma.login_screen` `aPhotoIsRound`. Looked at enlarged in SDDM's own greeter at scale 1 and 1.25, with a photo and without. The lint passes on this repository.
