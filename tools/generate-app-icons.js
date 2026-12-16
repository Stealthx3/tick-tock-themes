// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Writes Ember's app icons:
//   tools/generate-app-icons.sh [<the artbook's app-glyphs.js>]
// (in a container with Inkscape, Node and the Inter font).
//
// icons/ember-apps/apps.json says which drawing is which app's, and which
// stands for a kind of app. With the
// artbook's file given, the drawings of those glyphs are read into
// icons/ember-apps/drawings.json first (the drawings alone: which apps they are
// for is apps.json's), so a new glyph set is one run. Glyphs apps.json does not
// use are named on the console and left out.
//
// Out: icons/ember-apps/glyphs/<key>.svg; aliases.txt, what each is in the icon
// theme (apps/scalable/<name>, kinds/<kind>), which CMake makes links of; and
// docs/app-icons.md. Every
// glyph is `currentColor` on KDE's ColorScheme-Text class. Text becomes paths.
// The disc behind a badge is cut out of the glyph, so whatever is behind the
// icon shows through it.
const fs = require("fs");
const os = require("os");
const path = require("path");
const { execFileSync } = require("child_process");

const root = path.join(__dirname, "..");
const dir = path.join(root, "icons/ember-apps");
const table = JSON.parse(fs.readFileSync(path.join(dir, "apps.json"), "utf8"));
const entries = {}; // file name of the glyph -> its entry
for (const [kind, entry] of Object.entries(table.kinds))
    entries["kind-" + kind] = entry;
Object.assign(entries, table.apps);
const drawingOf = key => entries[key].drawing ?? key;
// What an app that does not recolor icons shows: Ember's label color.
const label = JSON.parse(fs.readFileSync(path.join(root, "themes/ember/theme.json"), "utf8")).colors.label.slice(0, 7);

const stroke = 'fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"';
// The badge's place, as app-glyphs.js' glyphBody() draws it.
const badge = { cx: 18.5, cy: 18.5, hole: 6.6, scale: 0.38 };

function fail(why) {
    console.error("generate-app-icons: " + why);
    process.exit(1);
}

// ---- the drawings
const drawingsFile = path.join(dir, "drawings.json");
if (process.argv[2]) {
    const { G, BADGE } = require(path.resolve(process.argv[2]));
    const used = [...new Set(Object.keys(entries).map(drawingOf))].filter(k => !k.startsWith("tt-")).sort();
    const missing = used.filter(k => !G[k]);
    if (missing.length)
        fail("the artbook's file has no " + missing.join(", "));
    const glyphs = Object.fromEntries(used.map(k => [k, G[k].badge ? { body: G[k].b, badge: G[k].badge } : { body: G[k].b }]));
    const badges = Object.fromEntries([...new Set(Object.values(glyphs).map(g => g.badge).filter(Boolean))].sort().map(k => [k, BADGE[k]]));
    fs.writeFileSync(drawingsFile, JSON.stringify({ glyphs, badges }, null, 1) + "\n");
    const left = Object.keys(G).filter(k => !glyphs[k]);
    if (left.length)
        console.warn("left out, no app in apps.json uses them: " + left.join(", "));
}
const A = JSON.parse(fs.readFileSync(drawingsFile, "utf8"));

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
    const drawing = drawingOf(key);
    if (drawing.startsWith("tt-")) { // a slice icon, as it is
        const svg = fs.readFileSync(path.join(root, "icons/hicolor/scalable/actions", drawing + ".svg"), "utf8");
        return svg.slice(svg.indexOf(">", svg.indexOf("<svg")) + 1, svg.lastIndexOf("</svg>")).replace(/#000000/g, "currentColor");
    }
    const g = A.glyphs[drawing];
    const body = withoutText(key, g.body);
    if (!g.badge)
        return body;
    if (!A.badges[g.badge])
        fail(`${key}: no badge "${g.badge}"`);
    const at = +(badge.cx - 12 * badge.scale).toFixed(3);
    return cut(key, body) + `\n  <g transform="translate(${at} ${at}) scale(${badge.scale})" stroke-width="${+(2 / badge.scale * 0.75).toFixed(3)}">${withoutText(key, A.badges[g.badge])}</g>`;
}

// ---- names
const owner = {}; // icon name -> glyph key
const generic = new Set(table.generic);
for (const [key, { names }] of Object.entries(entries)) {
    for (const name of names) {
        if (generic.has(name))
            fail(`${key}: "${name}" is on the generic list`);
        if (!/^[A-Za-z0-9][A-Za-z0-9._+-]*$/.test(name))
            fail(`${key}: "${name}" cannot be an icon's file name`);
        if (owner[name])
            fail(`"${name}" is claimed by ${owner[name]} and ${key}`);
        owner[name] = key;
    }
}

// ---- out
const out = path.join(dir, "glyphs");
fs.rmSync(out, { recursive: true, force: true });
fs.mkdirSync(out);
const keys = Object.keys(entries).sort();
const aliases = [];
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
    if (key.startsWith("kind-"))
        aliases.push(`kinds/${key.slice(5)}\t${key}`);
    for (const name of entries[key].names)
        aliases.push(`apps/scalable/${name}\t${key}`);
}
fs.writeFileSync(path.join(dir, "aliases.txt"), "# Generated by tools/generate-app-icons.js: a file in the icon theme, tab, glyph.\n" + aliases.sort().join("\n") + "\n");
const list = names => [...names].sort().map(n => `\`${n}\``).join(", ");
fs.writeFileSync(path.join(root, "docs/app-icons.md"), `${fs.readFileSync(path.join(dir, "docs-intro.md"), "utf8").trim()}

## Kinds

| Kind | Names for the kind itself |
|---|---|
${Object.entries(table.kinds).map(([kind, { names }]) => `| ${kind} | ${list(names)} |`).join("\n")}

## Apps with a drawing of their own

${Object.keys(table.apps).length} apps.

| Drawing | Names |
|---|---|
${Object.keys(table.apps).sort().map(key => `| \`${key}\` | ${list(table.apps[key].names)} |`).join("\n")}
`);
console.log(`${keys.length} glyphs, ${aliases.length} files in the icon theme`);
