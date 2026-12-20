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
    // The hour hand, where the dial is a clock (the lock screen): the timepiece's
    // light hand beside its amber minute hand. Its size is a PLACEHOLDER.
    hour: { length: 62, width: 7.5, color: "#e9edf3" },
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

// Where the dial is: in the middle, a little above half the height. And how
// large, in device pixels, as Plymouth picks its sprites: 300 across, 600 on
// screens 1440 high and up.
var centerY = 0.463;
function radiusFor(deviceHeight) { return deviceHeight >= 1440 ? 300 : 150; }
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

// The lock screen while nobody is there: the dial is a clock, larger than at the
// start, with the time and the date on lines below its centre. When somebody
// comes it goes to its place on the login screen. All of it is a PLACEHOLDER:
// the study has no lock screen. Lengths are for the same dial on a screen
// `least` high or more; on a lower one all of it is smaller.
var lock = {
    centerY: 0.42, scale: 1.4, least: 760,
    time: { y: 306, size: 76, spacing: 2 }, date: { y: 360, size: 28 },
    // Over the person's own wallpaper.
    dim: "#a60e1116",
    // Under the field: the messages, then the rest, and what each takes.
    below: 16, message: 46, hint: 32, media: 92
};

// The study's times, in milliseconds.
var ms = { appear: 480, ripple: 600, handLag: 143.6, flash: 1200, move: 560, stage: 200, breath: 4000, login: 400, accept: 300, reject: 360,
    // Not in the study: the login screen fades in from black (maintainer,
    // 2026-12-16), and the Plasma splash the same way (2026-12-17), linearly.
    // How long is a PLACEHOLDER.
    fromBlack: 240,
    // The lock screen's (PLACEHOLDER): the login comes while the dial still
    // moves, and goes before it comes back.
    comesAt: 340, goes: 200 };
