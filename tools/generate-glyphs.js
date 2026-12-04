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
const root = path.join(__dirname, "..");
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
fs.writeFileSync(path.join(root, "docs/icons.md"), `# Ember's icons

The artbook's own line icons (24-unit grid, 2-unit stroke, round caps), generated from its mockup source by \`tools/generate-glyphs.js\`. A slice draws one by naming it in the menu's \`icon\`: **\`tt-<key>\`**. They install to the \`hicolor\` icon theme, so they resolve whatever icon theme the person uses, and the look tints them with the label colour. A slice whose label has no icon here (a user's folder, a contact, a reply phrase) keeps text, or its own app or file icon.

| Icon name | Slice labels in the artbook |
|---|---|
${rows.join("\n")}
`);
console.log(`${rows.length} icons`);
