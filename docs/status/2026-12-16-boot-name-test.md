# 2026-12-16 boot-name-test: the boot splash's test with a wide font

`plasma.boot_splash` `aLongNameIsMadeToFit` failed on Debian 13 with only DejaVu installed. The helper was right: in that wide font the test's two long names are cut to the very same picture, so the second time it said "nothing to change" (3), which the test took for a failure. Each name is now drawn in folders of its own. Only the test changed.
