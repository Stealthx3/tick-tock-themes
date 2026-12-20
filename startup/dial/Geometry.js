// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's dial as the startup study draws it ("Ember Plymouth splash"): one set
// of numbers for the boot splash's sprites (tools/generate-startup-assets.js),
// the login screen and the Plasma splash, so the dial is the same on all three
// and can be handed from one to the next. Lengths are for a dial of radius 150.
.pragma library

var dial = {
    radius: 150,
    disc: { radius: 149, fill: "#ed0e1118", edge: "#1affffff", edgeWidth: 1.5 }, // #aarrggbb
    ticks: {
        count: 60, majorEvery: 5, outer: 145.5,
        minor: { inner: 136.5, width: 1.8 },
        major: { inner: 126, width: 3.6 },
        rest: "#4dffffff", lit: "#ffb23f", hot: "#ffe2a8", glow: 2.2 // the blur round a hot tick
    },
    hand: { length: 93, width: 7.5, color: "#ffb23f" },
    hub: { radius: 9, color: "#ffb23f" },
    // The word under the dial: a name, never translated (maintainer, 2026-12-16).
    label: { text: "Tick-Tock", y: 240, size: 40, spacing: 2 }
};

// The boot splash's name of the system, where the splash has its word: a
// picture that startup/plymouth/boot-splash-name.cpp draws when the package is set
// up, as high as this and with its letters on this line; a longer name is set smaller,
// down to `least`, then cut. Below it are Plymouth's messages: a line that
// may take two, and a second one; `end` is below them all.
var systemName = { y: 240, size: 40, least: 24, spacing: 2, color: "#e9edf3", height: 64, baseline: 46, width: 900 };
var messages = { y: 284, second: 326, end: 386 };

// How large all of this is: pixels for each unit of the lengths here (maintainer,
// 2026-12-20). Where the display has a scale of its own, that decides, as for
// everything on the desktop: one of the display's own (logical) pixels. At a
// scale of exactly 1, which is also what a display has that nobody set, it is a
// share of the screen's height: 1 at 1080. `height` is in the display's own
// pixels. `scale` may be Screen.devicePixelRatio: on Wayland that is rounded up to
// a whole number, so it is 1 only where the scale is (or is less).
function unitFor(height, scale) { return Math.abs(scale - 1) < 0.005 ? Math.max(least, height / 1080) : 1; }
// No smaller on low screens: text of 15 pixels, buttons of 32.
var least = 2 / 3;
// The same for the boot splash, in device pixels: it knows nothing else. No
// larger than its larger pictures, which are for 2160.
function bootUnitFor(deviceHeight) { return Math.min(2, Math.max(least, deviceHeight / 1080)); }
// Where the dial is: in the middle, a little above half the height.
var centerY = 0.463;
// The backdrop is stretched to the screen: its larger picture is for these.
var sharp = 1440;
// Its place on the login screen, as parts of the height and of its radius. What
// is below it there has lengths for the same dial, from the top of the picture
// down; `top` is that as a part of the height.
var login = {
    centerY: 210 / 1080, scale: 70 / 150,
    top: 400 / 1080, height: 390,
    avatar: { size: 160, edge: 5, glyph: 70, fill: "#1d222b" },
    name: { y: 200, size: 34 },
    field: { y: 260, width: 440, height: 68, size: 26, fill: "#ed0e1118", edge: "#1affffff" },
    pill: { height: 54, size: 24, side: 40, bottom: 26 },
    accent: dial.hand.color, text: "#e9edf3", muted: "#94e9edf3"
};

// The study's times, in milliseconds.
var ms = { appear: 480, ripple: 600, handLag: 143.6, flash: 1200, move: 560, stage: 200, breath: 4000, login: 400, accept: 300, reject: 360,
    // Not in the study: the login screen fades in from black (maintainer,
    // 2026-12-16), and the Plasma splash the same way (2026-12-17), linearly.
    // How long is a PLACEHOLDER.
    fromBlack: 240 };
