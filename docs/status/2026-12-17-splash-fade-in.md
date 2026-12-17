# 2026-12-17 splash-fade-in: the Plasma splash fades in from black

The maintainer's decision (2026-12-17): after the black between the login and the session, Ember's Plasma splash fades in briefly instead of appearing at once.

**Done**
- **Ember fades in** as the login screen does: a black cover over the splash goes away in the login screen's time and curve (`Geometry.ms.fromBlack`, 240 ms, linear; its length still a PLACEHOLDER). It starts on the splash's first frame on the screen, not when the QML is made: ksplashqml can make it well before its window shows, and the old 480 ms ease-out fade of the content started at creation, so it was likely over, or nearly, by then: most probably why the splash seemed to appear at once. A timer brings it after 3 s whatever happens, as on the login screen.
- **Nothing moves before it is all there**, as on the login screen: the dial waits at the login screen's place until the fade is over, then comes to the middle. Stages that come during the fade are taken after it.
- **Ember Still** (and Ember with animations off) is there at once, with no fade.
- **It holds nothing up:** ksplashqml closes the splash at the sixth stage whether it has faded in or not.
- Docs: `docs/plasma-theme.md` ("From black"), `docs/login-screen.md`.

**Tests** (`plasma.startup_splash`)
- `emberFadesInFromBlack`: the first frame is black, also when the window comes 500 ms late; the cover is whole at the first frame swap; the fade has more than three steps, ends about 240 ms after the first frame and follows a straight line (an ease-out curve or a 480 ms fade fails); at its end the backdrop is as bright as Ember Still's; the dial does not move before; the ring still reaches its stages.
- `stillIsThereAtOnce`: Ember Still's first frame is already the splash; the cover never shows.
- `keyFrames` saves the fade by how far it is, then the move and stages.
- Checked against mutants: an ease-out fade, a 480 ms fade, a fade started at creation, and the move during the fade each fail the test.
- Run on Debian 13 (Qt 6.8.2), Ubuntu 26.04 (6.10.2) and Arch (6.12.1) offscreen; and in a headless KWin on the Dell's GPU (threaded render loop, vsync driver): the fade there ends about 290 ms after the first frame, the queued start costing a frame or three. There, `ksplashqml --test --window org.ticktock.ember.desktop` ran its stages and closed by itself after 8 s.

**Not checked:** a real login. The Dell logs in by itself and must not be logged out; no lab virtual machine with SDDM and Plasma is there now. Whether the fade covers the very first frame KWin shows after the black can only be seen there.
