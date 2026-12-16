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
// icon pages (section 1.2, p. 18, "Music"): the same paths, read from the PDF.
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
// PLACEHOLDERS: glyphs the artbook does not draw, made in its line style for
// the Table's widget pie and the Timepiece until it does. The artbook's own win on a clash.
const placeholders = {
    addwidget: ['Add widget', '<rect x="3.5" y="3.5" width="7" height="7" rx="2"/><rect x="13.5" y="3.5" width="7" height="7" rx="2"/><rect x="3.5" y="13.5" width="7" height="7" rx="2"/><path d="M17 13.5v7M13.5 17h7"/>'],
    lock: ['Lock in place', '<rect x="5" y="10.5" width="14" height="10" rx="2"/><path d="M8 10.5V8a4 4 0 0 1 8 0v2.5"/>'],
    widgetactions: ['Widget actions', '<rect x="3.5" y="3.5" width="17" height="17" rx="3"/><path d="M8 12h.01M12 12h.01M16 12h.01"/>'],
    overlayonly: ['Overlay only', '<path d="M12 3.5l8.5 4.5-8.5 4.5L3.5 8z"/><path d="M3.5 13l8.5 4.5 8.5-4.5" stroke-dasharray="2 3"/>'],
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
for (const [key, [label, body]] of Object.entries(placeholders)) {
    if (!(key in I)) {
        I[key] = body;
        ICON_FOR[`${label} (placeholder, not in the artbook)`] = key;
    }
}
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
