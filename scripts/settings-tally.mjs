#!/usr/bin/env node
// Usage: node scripts/settings-tally.mjs [docs/settings-map.md] — counts for check 6.4 and the unreachable items.
// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
import { readFileSync } from "node:fs";
const path = process.argv[2] ?? new URL("../docs/settings-map.md", import.meta.url);
const reachable = ["Built", "By design", "Not release 1"];
const states = [...reachable, "Missing", "Disabled", "Waits", "To check"];
const counts = {}, open = [], unknown = [];
let table = false;
for (const line of readFileSync(path, "utf8").split("\n")) {
    if (!line.startsWith("|")) { table = false; continue; }
    // Only the setting tables: their header starts "Setting" and ends "State".
    const cells = line.replace(/\\\|/g, "\u0000").split("|").slice(1, -1).map(c => c.trim());
    if (cells[0] === "Setting" && cells.at(-1) === "State") { table = true; continue; }
    if (!table || /^-+$/.test(cells[0])) continue;
    const state = states.find(s => cells.at(-1).startsWith(s));
    if (!state) { unknown.push(`${cells[0]}: "${cells.at(-1)}"`); continue; }
    counts[state] = (counts[state] ?? 0) + 1;
    if (!reachable.includes(state)) open.push(`${state}: ${cells[0]} (${cells[1] || "no owner"})`);
}
console.log(states.filter(s => counts[s]).map(s => `${s} ${counts[s]}`).join(" · "));
for (const l of open) console.log(l);
for (const l of unknown) console.log(`Unknown state: ${l}`);
console.log(open.length || unknown.length ? `6.4: not passed (${open.length + unknown.length} unreachable)` : "6.4: passed");
process.exit(open.length || unknown.length ? 1 : 0);
