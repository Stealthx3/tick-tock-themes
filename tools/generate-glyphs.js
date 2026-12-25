// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Writes the artbook's slice icons as SVG files:
//   node tools/generate-glyphs.js <path to the artbook's mockup-gen/icons.js>
// The status glyphs come from tray-scenes.js beside it.
// Each key becomes icons/hicolor/scalable/actions/tt-<key>.svg, and
// docs/icons.md lists the names with the slice labels the artbook gives them.
const fs = require("fs");
const path = require("path");
const { I, ICON_FOR } = require(path.resolve(process.argv[2]));
// The tray scenes add status glyphs (battery, VPN, brightness and so on) to
// the same set; only their definitions are run.
const tray = fs.readFileSync(path.join(path.dirname(path.resolve(process.argv[2])), "tray-scenes.js"), "utf8");
const defs = tray.slice(tray.indexOf("// Extra line icons"), tray.indexOf("const wall ="));
if (!defs.includes("I.battery"))
    throw new Error("tray-scenes.js: the status glyphs were not found");
new Function("I", "f", defs)(I, n => n.toFixed(1));
// The artbook's glyphs that icons.js does not have yet, from edition 5.17's
// icon pages (section 1.2, pp. 18 and 19): the same paths, read from the PDF.
const edition517 = {
    repeat: ['Repeat', '<path d="M4 11V9.5A3.5 3.5 0 0 1 7.5 6H19M16 3l3 3-3 3M20 13v1.5a3.5 3.5 0 0 1-3.5 3.5H5M8 21l-3-3 3-3"/>'],
    players: ['Players', '<path d="M3.5 6.5h11v9h-11ZM9.5 18.5h11v-9"/>'],
    seek: ['Seek', '<path d="M3 12h18M3 8v8M21 8v8"/><circle cx="9" cy="12" r="2.5" fill="currentColor"/>'],
};
for (const [key, [label, body]] of Object.entries(edition517)) {
    if (!(key in I)) {
        I[key] = body;
        ICON_FOR[label] = key;
    }
}
// The rest of edition 5.17's icon set, and where each glyph is in the book:
// icons/artbook-ed517.json. Its drawn glyphs win over the placeholders below.
const root = path.join(__dirname, "..");
const book = JSON.parse(fs.readFileSync(path.join(root, "icons/artbook-ed517.json"), "utf8"));
for (const [key, glyph] of Object.entries(book.drawn)) {
    if (!(key in I))
        I[key] = glyph.body;
}
// Glyphs edition 5.17 does not draw, chosen by the maintainer for the next one
// (icons/artbook-next.json, 2026-12-18). The artbook's own win on a clash.
const next = JSON.parse(fs.readFileSync(path.join(root, "icons/artbook-next.json"), "utf8")).drawn;
// The artbook draws these two in its set, under other keys' shapes.
const shapes = {
    addwidget: '<rect x="3.5" y="3.5" width="7" height="7" rx="2"/><rect x="13.5" y="3.5" width="7" height="7" rx="2"/><rect x="3.5" y="13.5" width="7" height="7" rx="2"/><path d="M17 13.5v7M13.5 17h7"/>',
    // The previous desktop: the next-desktop glyph, mirrored
    // (tick-tock-context-pies#98, live walk LW-59).
    prevdesk: '<g transform="matrix(-1 0 0 1 24 0)">' + I.nextdesk + '</g>',
};
for (const [key, body] of Object.entries(shapes)) {
    if (!(key in I))
        I[key] = body;
}
for (const [key, { label, body }] of Object.entries(next)) {
    if (key in I)
        throw new Error(`artbook-next.json: the artbook has tt-${key} now; take it out there`);
    I[key] = body;
    ICON_FOR[`${label} (for the next edition)`] = key;
}
// Pictures Breeze has that Ember lacked, from the coverage sheets the
// maintainer approves (icons/breeze-sheets.json, from 2026-12-22).
const sheets = JSON.parse(fs.readFileSync(path.join(root, "icons/breeze-sheets.json"), "utf8")).drawn;
for (const [key, { label, body }] of Object.entries(sheets)) {
    if (key in I)
        throw new Error(`breeze-sheets.json: tt-${key} is drawn already; take it out there`);
    I[key] = body;
    ICON_FOR[`${label} (coverage sheet)`] = key;
}
for (const [label, , key] of [...book.inventory, ...book.plates]) {
    if (!(key in I))
        throw new Error(`artbook-ed517.json: ${label} names tt-${key}, which is not drawn`);
    if (!/\(/.test(label))
        ICON_FOR[label] = key;
}
const out = path.join(root, "icons/hicolor/scalable/actions");
fs.mkdirSync(out, { recursive: true });
const labels = {};
for (const [label, key] of Object.entries(ICON_FOR)) (labels[key] ??= []).push(label);
const rows = [];
for (const [key, body] of Object.entries(I)) {
    const drawn = body.replaceAll("currentColor", "#000000");
    fs.writeFileSync(path.join(out, `tt-${key}.svg`),
        // REUSE-IgnoreStart
        `<?xml version="1.0" encoding="UTF-8"?>\n<!-- SPDX-FileCopyrightText: Tick-Tock contributors -->\n<!-- SPDX-License-Identifier: GPL-2.0-or-later -->\n` +
        // REUSE-IgnoreEnd
        `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="#000000" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">${drawn}</svg>\n`);
    rows.push(`| \`tt-${key}\` | ${(labels[key] ?? []).join(", ")} |`);
}
// The same glyphs under freedesktop names (the icon theme) and in the Plasma
// style: icons/freedesktop.txt and icons/plasma-style.txt.
const lines = file => fs.readFileSync(path.join(root, "icons", file), "utf8").split("\n").filter(l => l && !l.startsWith("#")).map(l => l.split("\t"));
const themeNames = {}, styleNames = {};
for (const [name, key] of lines("freedesktop.txt")) {
    if (!(key in I))
        throw new Error(`freedesktop.txt: ${name} names tt-${key}, which is not drawn`);
    (themeNames[key] ??= []).push("`" + name.replace("/scalable/", "/") + "`");
}
for (const [file, element, key] of lines("plasma-style.txt")) {
    if (!(key in I))
        throw new Error(`plasma-style.txt: ${element} names tt-${key}, which is not drawn`);
    (styleNames[key] ??= []).push("`" + file + ":" + element + "`");
}
const drawnNow = Object.keys(book.drawn);
const inventory = [...book.inventory.map(([label, page, key]) => [label, `${page}`, key]),
                   ...book.plates.map(([label, page, key]) => [label, `${page} (plate)`, key])];
const table = inventory.map(([label, page, key]) =>
    `| ${label} | ${page} | \`tt-${key}\`${drawnNow.includes(key) ? " (drawn for 5.17)" : ""} | ${(themeNames[key] ?? ["—"]).join(", ")} | ${(styleNames[key] ?? ["—"]).join(", ")} |`);
const keys = new Set(inventory.map(([, , key]) => key));
const named = [...keys].filter(key => themeNames[key]).length;
const styled = [...keys].filter(key => styleNames[key]).length;
fs.writeFileSync(path.join(root, "docs/icons.md"), `# Ember's icons

The artbook's own line icons (24-unit grid, 2-unit stroke, round caps), generated from its mockup source and \`icons/artbook-ed517.json\` by \`tools/generate-glyphs.js\`. A slice draws one by naming it in the menu's \`icon\`: **\`tt-<key>\`**. They install to the \`hicolor\` icon theme, so they resolve whatever icon theme the person uses, and the look tints them with the label colour. A slice whose label has no icon here (a user's folder, a contact, a reply phrase) keeps text, or its own app or file icon.

The same files are Ember's icons in the rest of Plasma too (one source, more install names; the build makes them, and \`glyph_parity\` fails when one set has a glyph the other lacks):
- **The icon theme \`org.ticktock.ember\`** has every glyph in \`glyphs/tt-<key>.svg\`, and under freedesktop names in \`actions\`, \`categories\`, \`devices\`, \`places\`, \`preferences\` and \`status\` (\`icons/freedesktop.txt\`), so Plasma and apps draw Ember's glyph wherever the artbook has one; Breeze stays the fallback. KDE drops the last parts of a name within one theme before it asks the next, so Ember links to Breeze's own file for each name its shorter ones would hide (\`icons/breeze-names.txt\`, written by \`tools/update-breeze-names.py\`: run it after changing \`icons/freedesktop.txt\`). Its app icons are in \`docs/app-icons.md\`.
- **The Plasma style \`org.ticktock.ember\`** has \`icons/<file>.svg\` for the system icons Plasma looks up there first (\`icons/plasma-style.txt\`); elements left out come from the icon theme.
- **In Tick-Tock** a slice asks for the \`tt-\` name. With Ember (the \`ticktock\` theme source), a freedesktop name the icon theme gives a glyph (an app's menu, \`folder\`) also draws the glyph (\`src/renderer/iconsource.cpp\`), and app icons and kinds come from the icon theme as in Plasma (\`appicons.cpp\`).

## The artbook's icon set, edition 5.17

Every glyph the icon pages of edition 5.17 draw (section 1.2, pp. 18 and 19; p. 17 shows a sample of them), and the ones the plates add. The plates are pictures drawn from the same set. ${inventory.length} labels, ${keys.size} glyphs; ${drawnNow.length} were drawn for 5.17 from the PDF's own vectors. ${named} of them have freedesktop names in the icon theme, ${styled} are in the Plasma style.

| Artbook label | Page | Tick-Tock | Icon theme \`org.ticktock.ember\` | Plasma style \`icons/\` |
|---|---|---|---|---|
${table.join("\n")}

## For the next edition

The artbook does not draw these ${Object.keys(next).length} glyphs. The maintainer chose them on 2026-12-18 from a contact sheet, all but the outlined folders: a person's folders and plain folders keep Breeze's solid ones; Sort by and View came from a second sheet the same day. View has no freedesktop name, because \`view-list-icons\` is also the button that shows a folder as icons. The drawings are in \`icons/artbook-next.json\`, for the next edition's icon pages.

| Glyph | Tick-Tock | Icon theme \`org.ticktock.ember\` | Plasma style \`icons/\` |
|---|---|---|---|
${Object.entries(next).map(([key, { label }]) => `| ${label} | \`tt-${key}\` | ${(themeNames[key] ?? ["—"]).join(", ")} | ${(styleNames[key] ?? ["—"]).join(", ")} |`).join("\n")}

**Levels.** A reading between two pictures takes the nearer one: Wi-Fi \`tt-wifi-0\`, \`-1\`, \`-2\`, \`tt-wifi\`; volume \`tt-volume-low\`, \`tt-volume\`, \`tt-volume-high\`; battery \`tt-battery-empty\`, \`-25\`, \`-50\`, \`tt-battery\`, \`tt-battery-full\`. Breeze's names that say more than the level (a locked or limited network, volume over 100%) stay Breeze's. The Plasma style's battery is drawn from parts and stays Breeze's too.

## Breeze's other pictures

Ember draws every picture Breeze has (the maintainer, 2026-12-22), everyday KDE pictures first, a sheet of up to 48 at a time; each sheet is approved before it ships. These ${Object.keys(sheets).length} come from those sheets, in \`icons/breeze-sheets.json\`. Folders are Ember's too from now on: the choice of 2026-12-18 to keep Breeze's solid folders is replaced.

| Glyph | Sheet | Tick-Tock | Icon theme \`org.ticktock.ember\` |
|---|---|---|---|
${Object.entries(sheets).map(([key, { sheet, number, label }]) => `| ${label} | ${sheet}, no. ${number} | \`tt-${key}\` | ${(themeNames[key] ?? ["—"]).join(", ")} |`).join("\n")}

## Every icon

| Icon name | Slice labels in the artbook |
|---|---|
${rows.join("\n")}

# App icons

Ember's line glyphs for apps are an icon theme of their own: \`docs/app-icons.md\`.
`);
console.log(`${rows.length} icons; ${inventory.length} artbook labels, ${keys.size} glyphs, ${drawnNow.length} drawn for 5.17`);
