// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The pictures behind Ember's startup dial, from startup/dial/Geometry.js:
//   node tools/generate-startup-assets.js      (needs rsvg-convert)
// startup/dial/images: the wallpaper, dimmed, at 1x and 2x, and the glow of a
// hot tick.
// startup/plymouth: the boot splash's sprites, at 1x and 2x, and numbers.cmake,
// what its script takes from Geometry.js.
// startup/login/images: the login screen's icons, from startup/login/icons.
const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");

const root = path.join(__dirname, "..");
const g = new Function(fs.readFileSync(path.join(root, "startup/dial/Geometry.js"), "utf8").replace(".pragma library", "") + "; return { ...dial, centerY, systemName, messages, least, sharp };")();
const out = path.join(root, "startup/dial/images");
fs.mkdirSync(out, { recursive: true });
const f = n => +n.toFixed(1);

// The study's wallpaper: the artbook plates' backdrop with a great dial.
let lines = "";
for (let k = 0; k < 120; ++k) {
    const big = k % 10 === 0, a = k * 3 * Math.PI / 180, r = big ? 600 : 625;
    lines += `<path d="M${f(1700 + r * Math.sin(a))} ${f(380 - r * Math.cos(a))}L${f(1700 + 650 * Math.sin(a))} ${f(380 - 650 * Math.cos(a))}" stroke-width="${big ? 3 : 1.5}"/>`;
}
const wallpaper = `<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="1080" viewBox="0 0 1920 1080" preserveAspectRatio="none"><defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#16303a"/><stop offset=".55" stop-color="#1c2533"/><stop offset="1" stop-color="#2b2230"/></linearGradient></defs><rect width="1920" height="1080" fill="url(#g)"/><g fill="none" stroke="#fff" stroke-opacity=".08" stroke-linecap="round">${lines}</g><rect width="1920" height="1080" fill="#080a0e" fill-opacity=".55"/></svg>`;
for (const u of [1, 2])
    execFileSync("rsvg-convert", ["-z", String(u), "-o", path.join(out, `wallpaper-dim${u === 2 ? "@2x" : ""}.png`)], { input: wallpaper });

// The glow, at 4 pixels a unit: twice the 2x dial.
for (const kind of ["minor", "major"]) {
    const t = g.ticks[kind], pad = 4 * g.ticks.glow, w = t.width + 2 * pad, h = g.ticks.outer - t.inner + t.width + 2 * pad;
    const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${w * 4}" height="${h * 4}" viewBox="0 0 ${w} ${h}"><defs><filter id="b" filterUnits="userSpaceOnUse" x="0" y="0" width="${w}" height="${h}"><feGaussianBlur stdDeviation="${g.ticks.glow}"/></filter></defs><rect x="${pad}" y="${pad}" width="${t.width}" height="${h - 2 * pad}" rx="${t.width / 2}" fill="${g.ticks.lit}" filter="url(#b)"/></svg>`;
    execFileSync("rsvg-convert", ["-o", path.join(out, `tick-glow-${kind}.png`)], { input: svg });
}

// ---- the boot splash
const boot = path.join(root, "startup/plymouth");
const images = path.join(boot, "images");
fs.mkdirSync(images, { recursive: true });
// #aarrggbb, QML's order, as SVG paint.
const paint = (what, c) => c.length === 9 ? `${what}="#${c.slice(3)}" ${what}-opacity="${(parseInt(c.slice(1, 3), 16) / 255).toFixed(4)}"` : `${what}="${c}"`;
function png(name, width, height, body, background = "") {
    const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}" viewBox="0 0 ${width} ${height}"><defs><filter id="b" filterUnits="userSpaceOnUse" x="-1000" y="-1000" width="2000" height="2000"><feGaussianBlur stdDeviation="${g.ticks.glow}"/></filter></defs>${background}${body}</svg>`;
    execFileSync("rsvg-convert", ["-o", path.join(images, name)], { input: svg });
}
const at = (r, k) => [r * Math.sin(k * Math.PI / 30), -r * Math.cos(k * Math.PI / 30)];
function tick(k, color, extra = "") {
    const kind = k % g.ticks.majorEvery === 0 ? g.ticks.major : g.ticks.minor;
    const [x0, y0] = at(kind.inner, k), [x1, y1] = at(g.ticks.outer, k);
    return `<line x1="${x0.toFixed(4)}" y1="${y0.toFixed(4)}" x2="${x1.toFixed(4)}" y2="${y1.toFixed(4)}" stroke-width="${kind.width}" stroke-linecap="round" ${paint("stroke", color)} ${extra}/>`;
}
const CELL = 44; // a hot major tick, its glow and all, whatever its angle
let places = "";
for (const u of [1, 2]) {
    const suffix = u === 2 ? "@2x" : "";
    // Each in a square `size` units wide, the dial's centre in its middle.
    const square = (name, size, body) => png(name + suffix + ".png", size * u, size * u, `<g transform="translate(${size * u / 2} ${size * u / 2}) scale(${u})">${body}</g>`);
    let rest = "";
    for (let k = 0; k < 60; ++k)
        rest += tick(k, g.ticks.rest);
    square("disc", 2 * g.radius, `<circle r="${g.disc.radius}" ${paint("fill", g.disc.fill)} ${paint("stroke", g.disc.edge)} stroke-width="${g.disc.edgeWidth}"/>${rest}`);
    square("hand", 200, `<line x1="0" y1="0" x2="0" y2="${-g.hand.length}" stroke="${g.hand.color}" stroke-width="${g.hand.width}" stroke-linecap="round"/>`);
    square("hub", 60, `<circle r="${g.hub.radius}" fill="${g.hub.color}"/>`);
    square("lock", 60, `<circle r="26" fill="${g.hub.color}"/><g transform="translate(-12 -14)" fill="none" stroke="#0e1116" stroke-width="2.4" stroke-linecap="round"><rect x="3" y="11" width="18" height="13" rx="2.5"/><path d="M7 11V8a5 5 0 0 1 10 0v3"/></g>`);
    let lit = "", hot = "";
    const tx = [], ty = [];
    for (let k = 0; k < 60; ++k) {
        const kind = k % g.ticks.majorEvery === 0 ? g.ticks.major : g.ticks.minor;
        const [mx, my] = at((kind.inner + g.ticks.outer) / 2, k).map(v => Math.round(v * u - CELL * u / 2));
        tx.push(mx);
        ty.push(my);
        const cell = body => `<svg x="${k * CELL * u}" y="0" width="${CELL * u}" height="${CELL * u}"><g transform="translate(${-mx} ${-my}) scale(${u})">${body}</g></svg>`;
        lit += cell(tick(k, g.ticks.lit));
        hot += cell(tick(k, g.ticks.lit, 'filter="url(#b)" opacity=".9"') + tick(k, g.ticks.hot));
    }
    png("ticks-lit" + suffix + ".png", 60 * CELL * u, CELL * u, lit);
    png("ticks-hot" + suffix + ".png", 60 * CELL * u, CELL * u, hot);
    places += `if (SET == ${u}) {\n  CELL = ${CELL * u};\n${tx.map((x, k) => `  TX[${k}] = ${x}; TY[${k}] = ${ty[k]};`).join("\n")}\n}\n`;
}
// REUSE-IgnoreStart
fs.writeFileSync(path.join(boot, "numbers.cmake"), `# SPDX-FileCopyrightText: Tick-Tock contributors
# SPDX-License-Identifier: GPL-2.0-or-later
# Written by tools/generate-startup-assets.js from startup/dial/Geometry.js.
set(CENTER_Y ${g.centerY})
set(NAME_Y ${g.systemName.y})
set(NAME_BASELINE ${g.systemName.baseline})
set(NAME_HEIGHT ${g.systemName.height})
set(NAME_WIDTH ${g.systemName.width})
set(NAME_SIZE ${g.systemName.size})
set(NAME_LEAST ${g.systemName.least})
set(NAME_SPACING ${g.systemName.spacing})
set(NAME_COLOR ${g.systemName.color.replace("#", "0x")})
set(LEAST ${g.least.toFixed(4)})
set(SHARP ${g.sharp})
set(MESSAGE_Y ${g.messages.y})
set(MESSAGE_SECOND ${g.messages.second})
set(MESSAGE_END ${g.messages.end})
set(TICK_PLACES [[
${places}]])
`);
// REUSE-IgnoreEnd

// ---- the login screen: PNGs, as SDDM runs without Qt's SVG plugin
const login = path.join(root, "startup/login");
fs.mkdirSync(path.join(login, "images"), { recursive: true });
for (const file of fs.readdirSync(path.join(login, "icons")))
    execFileSync("rsvg-convert", ["-w", "160", "-h", "160", "-o", path.join(login, "images", file.replace(".svg", ".png")), path.join(login, "icons", file)]);
