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
// PLACEHOLDERS: glyphs the artbook does not draw, made in its line style for
// the Table's widget pie and the Timepiece until it does. The artbook's own win on a clash.
const placeholders = {
    addwidget: ['Add widget', '<rect x="3.5" y="3.5" width="7" height="7" rx="2"/><rect x="13.5" y="3.5" width="7" height="7" rx="2"/><rect x="3.5" y="13.5" width="7" height="7" rx="2"/><path d="M17 13.5v7M13.5 17h7"/>'],
    // The Timepiece's Bluetooth indicator: the artbook's rune, struck
    // through, or with a dot either side.
    'bluetooth-off': ['Bluetooth off', I.bluetooth + '<path d="M4 4l16 16"/>'],
    'bluetooth-connected': ['Bluetooth connected', I.bluetooth + '<path d="M3.5 12h.01M20.5 12h.01"/>'],
    // Wired network (Ethernet), beside the artbook's wifi and offline: a
    // box linked down to three (the Timepiece's status on a wired-only
    // machine, tick-tock-timepiece#156). PLACEHOLDER shape until the artbook
    // draws one.
    wired: ['Wired network', '<rect x="9" y="3" width="6" height="5" rx="1"/><path d="M12 8v4M5 12h14M5 12v3.5M12 12v3.5M19 12v3.5"/><rect x="2.5" y="15.5" width="5" height="5" rx="1"/><rect x="9.5" y="15.5" width="5" height="5" rx="1"/><rect x="16.5" y="15.5" width="5" height="5" rx="1"/>'],
    // The previous desktop: the artbook's next-desktop glyph, mirrored
    // (tick-tock-context-pies#98, live walk LW-59).
    // The Timepiece's power profiles (its closing list): a gauge, the needle
    // straight up for balanced and swung right for performance.
    balanced: ['Balanced power', '<path d="M4 17.5a8 8 0 1 1 16 0"/><path d="M6.6 12.2l1 .8M12 9.5v1.2M17.4 12.2l-1 .8"/><path d="M12 17.5V12"/>'],
    performance: ['Performance power', '<path d="M4 17.5a8 8 0 1 1 16 0"/><path d="M6.6 12.2l1 .8M12 9.5v1.2M17.4 12.2l-1 .8"/><path d="M12 17.5l3.9-3.9"/>'],
    prevdesk: ['Previous desktop', '<g transform="matrix(-1 0 0 1 24 0)">' + I.nextdesk + '</g>'],
    // Copy to…: the artbook's Move to… folder, with a plus for the copy in
    // place of its arrow (tick-tock-context-pies' file pie, "Copy to").
    // More: three dots, unframed (the A to Z reel's More orbit,
    // tick-tock-controls#76). PLACEHOLDER shape until the artbook draws one.
    more: ['More', '<path d="M5.5 12h.01M12 12h.01M18.5 12h.01" stroke-width="3.2"/>'],
    // Repeat one song: the artbook's Repeat with a small 1 (the music
    // control). PLACEHOLDER until the artbook draws one.
    'repeat-one': ['Repeat one', I.repeat + '<path d="M10.8 11.2l1.5-1.2v4.5"/>'],
    // Choose the player automatically (the music control, whose study draws
    // it): an A in an open circle with an arrow. PLACEHOLDER until the artbook
    // has one.
    auto: ['Automatic', '<path d="M8 16.5 12 7l4 9.5M9.4 13.2h5.2"/><path d="M20.2 8.5A9 9 0 1 0 21 12M21 4v4.8h-4.8"/>'],
    copyto: ['Copy to…', '<path d="M3 7.5a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2Z"/><path d="M12 10.5v6M9 13.5h6"/>'],
};
// What docs/icons.md says of each placeholder, after its label.
const notes = {
    copyto: "`tt-moveto`'s folder with a plus",
    more: "three dots, unframed, unlike `tt-widgetactions`; the A to Z reel's More orbit, tick-tock-controls#76; its exact shape is a PLACEHOLDER pending the artbook",
    prevdesk: "`tt-nextdesk` mirrored",
    wired: "a box linked down to three, beside `tt-wifi` and `tt-offline`; the Timepiece's network status on a wired-only machine, tick-tock-timepiece#156; its exact shape is a PLACEHOLDER pending the artbook",
    "repeat-one": "`tt-repeat` with a small 1; its exact shape is a PLACEHOLDER pending the artbook",
    auto: "an A in an open circle with an arrow, from the music control's study; its exact shape is a PLACEHOLDER pending the artbook",
    balanced: "a gauge, the needle up",
    performance: "a gauge, the needle to the right",
};
// A placeholder the artbook now draws (Add widget, Previous desktop) is the
// artbook's: its labels are the book's.
const inBook = new Set([...book.inventory, ...book.plates].map(([, , key]) => key));
for (const [key, [label, body]] of Object.entries(placeholders)) {
    if (!(key in I)) {
        I[key] = body;
        if (!inBook.has(key))
            ICON_FOR[`${label} (placeholder, not in the artbook${notes[key] ? ": " + notes[key] : ""})`] = key;
    }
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

**Not in the artbook, left to the maintainer.** The artbook draws one glyph for Wi-Fi, volume and battery: their level variants (\`network-wireless-60\`, \`audio-volume-low\`, \`battery-040\` and the like) stay Breeze's, and so does the Plasma style's battery (Plasma draws it from parts). The placeholders below are Ember's own until the artbook draws them.

## Every icon

| Icon name | Slice labels in the artbook |
|---|---|
${rows.join("\n")}

# App icons

Ember's line glyphs for apps are an icon theme of their own: \`docs/app-icons.md\`.
`);
console.log(`${rows.length} icons; ${inventory.length} artbook labels, ${keys.size} glyphs, ${drawnNow.length} drawn for 5.17`);
