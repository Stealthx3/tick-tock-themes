// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Writes Ember's app icons from the artbook's glyph source:
//   tools/generate-app-icons.sh        (in a container with what it needs)
//   node tools/generate-app-icons.js   (with inkscape 1.x and the Inter font)
//
// A new glyph set: replace icons/ember-apps/app-glyphs.js and run it again. It
// reads the source's G (glyphs), BADGE and GLYPH_FOR_ID (desktop file id to
// glyph), and icons/ember-apps/names.json for the other names of each app.
//
// Out: icons/ember-apps/glyphs/<key>.svg, one per glyph used; aliases.txt, the
// icon names of each, which CMake turns into the icon theme's links; and
// docs/app-icons.md. Every glyph is `currentColor` on KDE's ColorScheme-Text
// class. Text becomes paths. The disc behind a badge is cut out of the glyph,
// so whatever is behind the icon shows through it.
const fs = require("fs");
const os = require("os");
const path = require("path");
const { execFileSync } = require("child_process");

const root = path.join(__dirname, "..");
const dir = path.join(root, "icons/ember-apps");
const A = require(path.join(dir, "app-glyphs.js"));
const table = JSON.parse(fs.readFileSync(path.join(dir, "names.json"), "utf8"));
// What an app that does not recolor icons shows: Ember's label color.
const label = JSON.parse(fs.readFileSync(path.join(root, "themes/ember/theme.json"), "utf8")).colors.label.slice(0, 7);

const stroke = 'fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"';
// The badge's place, as app-glyphs.js' glyphBody() draws it.
const badge = { cx: 18.5, cy: 18.5, hole: 6.6, scale: 0.38 };

function fail(why) {
    console.error("generate-app-icons: " + why);
    process.exit(1);
}

/// Runs inkscape on an SVG and returns the `d` of every path left in it.
function inkscape(svg, actions) {
    const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "app-icons-"));
    const from = path.join(tmp, "in.svg"), to = path.join(tmp, "out.svg");
    fs.writeFileSync(from, svg);
    execFileSync("inkscape", [from, `--actions=${actions};export-plain-svg;export-filename:${to};export-do`], { stdio: ["ignore", "ignore", "pipe"] });
    const out = fs.readFileSync(to, "utf8");
    fs.rmSync(tmp, { recursive: true });
    return out;
}
const page = body => `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24">${body}</svg>`;
const tidy = d => d.trim().replace(/\s+/g, " ").replace(/-?\d*\.\d+(e-?\d+)?/g, n => String(+(+n).toFixed(3)));
function onePath(svg, key) {
    const found = [...svg.matchAll(/<path\b[^>]*?\sd="([^"]+)"[^>]*>/g)].map(m => ({ d: m[1], whole: m[0] }));
    if (found.length !== 1 || /transform=/.test(svg.replace(/<defs[\s\S]*?<\/defs>/g, "")))
        fail(`${key}: inkscape left ${found.length} paths, or a transform`);
    return tidy(found[0].d);
}

/// A glyph's <text> as paths.
function withoutText(key, body) {
    return body.replace(/<text\b[^>]*>[^<]*<\/text>/g, text => {
        const d = onePath(inkscape(page(text.replace(/currentColor/g, "#000")), "select-by-element:text;object-to-path;select-clear;select-by-element:path;select-by-element:g;selection-ungroup;select-all;path-combine"), key);
        return `<path d="${d}" fill="currentColor" stroke="none"/>`;
    });
}

/// The body with the badge's disc cut out, as one filled path.
function cut(key, body) {
    const black = body.replace(/currentColor/g, "#000");
    const outline = onePath(inkscape(page(`<g id="body" ${stroke.replace("currentColor", "#000")}>${black}</g>`),
        "select-by-id:body;object-stroke-to-path;select-clear;select-all:no-groups;path-union"), key);
    const solid = inkscape(page(`<path d="${outline}"/><circle cx="${badge.cx}" cy="${badge.cy}" r="${badge.hole}"/>`), "select-all;path-difference");
    return `<path d="${onePath(solid, key)}" fill="currentColor" stroke="none"/>`;
}

function glyph(key) {
    const g = A.G[key];
    const body = withoutText(key, g.b);
    if (!g.badge)
        return body;
    if (!A.BADGE[g.badge])
        fail(`${key}: no badge "${g.badge}"`);
    const at = +(badge.cx - 12 * badge.scale).toFixed(3);
    return cut(key, body) + `\n  <g transform="translate(${at} ${at}) scale(${badge.scale})" stroke-width="${+(2 / badge.scale * 0.75).toFixed(3)}">${withoutText(key, A.BADGE[g.badge])}</g>`;
}

// ---- names
const byKey = {};   // glyph key -> Set of icon names
const owner = {};   // icon name -> glyph key
const generic = new Set(table.generic), reserved = new Set(table.reservedIds);
function claim(key, name, from) {
    if (generic.has(name))
        fail(`${from}: "${name}" is on the generic list`);
    if (!/^[A-Za-z0-9][A-Za-z0-9 ._()+-]*$/.test(name))
        fail(`${from}: "${name}" cannot be an icon's file name`);
    if (owner[name] && owner[name] !== key)
        fail(`"${name}" is claimed by ${owner[name]} and ${key} (${from})`);
    owner[name] = key;
    (byKey[key] ??= new Set()).add(name);
}
for (const [id, key] of Object.entries(A.GLYPH_FOR_ID)) {
    if (!A.G[key])
        fail(`${id}: no glyph "${key}"`);
    const stem = id.replace(/\.desktop$/, "");
    claim(key, reserved.has(stem) ? id : stem, id);
    // A snap's id is <snap>_<app>, and one app's are the same twice.
    const snap = stem.match(/^([a-z0-9-]+)_\1$/);
    if (snap)
        claim(key, snap[1], id);
}
for (const [id, names] of Object.entries(table.names)) {
    const key = A.GLYPH_FOR_ID[id];
    if (!key) {
        console.warn(`names.json: ${id} has no glyph in this source; skipped`);
        continue;
    }
    for (const name of names)
        claim(key, name, "names.json " + id);
}

// ---- out
const out = path.join(dir, "glyphs");
fs.rmSync(out, { recursive: true, force: true });
fs.mkdirSync(out);
const keys = Object.keys(byKey).sort();
const aliases = [], rows = [];
for (const key of keys) {
    if (!/^[a-z0-9-]+$/.test(key))
        fail(`"${key}" cannot be a file name`);
    const body = glyph(key);
    if (/<text|#000|#fff/.test(body))
        fail(`${key}: text or a fixed color is left`);
    fs.writeFileSync(path.join(out, key + ".svg"), `<?xml version="1.0" encoding="UTF-8"?>
<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->
<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24">
 <style type="text/css" id="current-color-scheme">.ColorScheme-Text { color: ${label}; }</style>
 <g class="ColorScheme-Text" ${stroke}>
  ${body}
 </g>
</svg>
`);
    const names = [...byKey[key]].sort();
    for (const name of names)
        aliases.push(`${name}\t${key}`);
    rows.push(`| \`${key}\` | ${names.map(n => `\`${n}\``).join(", ")} |`);
}
fs.writeFileSync(path.join(dir, "aliases.txt"), "# Generated by tools/generate-app-icons.js: icon name, tab, glyph.\n" + aliases.sort().join("\n") + "\n");
fs.writeFileSync(path.join(root, "docs/app-icons.md"), `# Ember's app icons

Generated by \`tools/generate-app-icons.js\`; do not edit. How they work, and how to swap the set: \`docs/icons.md\`, "App icons".

${keys.length} glyphs for ${aliases.length} icon names. An app that is not here keeps its own icon.

| Glyph | Icon names |
|---|---|
${rows.join("\n")}
`);
const unused = Object.keys(A.G).filter(k => !byKey[k]);
if (unused.length)
    console.warn("glyphs no app uses, left out: " + unused.join(", "));
console.log(`${keys.length} glyphs, ${aliases.length} names`);
