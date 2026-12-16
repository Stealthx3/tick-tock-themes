// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The pictures behind Ember's startup dial, from startup/dial/Geometry.js:
//   node tools/generate-startup-assets.js      (needs rsvg-convert)
// startup/dial/images: the wallpaper, and the glow of a hot tick.
const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");

const root = path.join(__dirname, "..");
const g = new Function(fs.readFileSync(path.join(root, "startup/dial/Geometry.js"), "utf8").replace(".pragma library", "") + "; return dial;")();
const out = path.join(root, "startup/dial/images");
fs.mkdirSync(out, { recursive: true });
// REUSE-IgnoreStart
const head = `<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->\n<!-- SPDX-License-Identifier: GPL-2.0-or-later -->\n`;
// REUSE-IgnoreEnd
const f = n => +n.toFixed(1);

// The study's wallpaper: the artbook plates' backdrop with a great dial.
let lines = "";
for (let k = 0; k < 120; ++k) {
    const big = k % 10 === 0, a = k * 3 * Math.PI / 180, r = big ? 600 : 625;
    lines += `<path d="M${f(1700 + r * Math.sin(a))} ${f(380 - r * Math.cos(a))}L${f(1700 + 650 * Math.sin(a))} ${f(380 - 650 * Math.cos(a))}" stroke-width="${big ? 3 : 1.5}"/>`;
}
fs.writeFileSync(path.join(out, "wallpaper.svg"), head + `<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="1080" viewBox="0 0 1920 1080" preserveAspectRatio="none"><defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#16303a"/><stop offset=".55" stop-color="#1c2533"/><stop offset="1" stop-color="#2b2230"/></linearGradient></defs><rect width="1920" height="1080" fill="url(#g)"/><g fill="none" stroke="#fff" stroke-opacity=".08" stroke-linecap="round">${lines}</g></svg>\n`);

// The glow, at 4 pixels a unit: twice the 2x dial.
for (const kind of ["minor", "major"]) {
    const t = g.ticks[kind], pad = 4 * g.ticks.glow, w = t.width + 2 * pad, h = g.ticks.outer - t.inner + t.width + 2 * pad;
    const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${w * 4}" height="${h * 4}" viewBox="0 0 ${w} ${h}"><defs><filter id="b" filterUnits="userSpaceOnUse" x="0" y="0" width="${w}" height="${h}"><feGaussianBlur stdDeviation="${g.ticks.glow}"/></filter></defs><rect x="${pad}" y="${pad}" width="${t.width}" height="${h - 2 * pad}" rx="${t.width / 2}" fill="${g.ticks.lit}" filter="url(#b)"/></svg>`;
    execFileSync("rsvg-convert", ["-o", path.join(out, `tick-glow-${kind}.png`)], { input: svg });
}
