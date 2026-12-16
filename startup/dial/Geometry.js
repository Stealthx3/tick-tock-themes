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

// Where the dial is: in the middle, a little above half the height. And how
// large, in device pixels, as Plymouth picks its sprites: 300 across, 600 on
// screens 1440 high and up.
var centerY = 0.463;
function radiusFor(deviceHeight) { return deviceHeight >= 1440 ? 300 : 150; }
// Its place on the login screen, as parts of the height and of its radius.
var login = { centerY: 210 / 1080, scale: 70 / 150 };

// The study's times, in milliseconds.
var ms = { appear: 480, ripple: 600, handLag: 143.6, flash: 1200, move: 560, stage: 200, breath: 4000 };
