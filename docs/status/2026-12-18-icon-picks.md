# The 48 glyphs the maintainer chose (2026-12-18, branch `feat/icon-picks`)

From the icon audit's contact sheet, the maintainer chose all but the outlined folders: "Solid folders are easier to spot in a file list."

## What was done

- **`icons/artbook-next.json`**: the 48 glyphs the artbook (edition 5.17) does not draw, with their labels, for its next edition. 40 are new or redrawn (`tt-copyto` is two folders now; a folder with a plus is New folder); eight were stand-ins and are chosen as they were. `tools/generate-glyphs.js` draws them beside the book's, and stops if the book gets one of them.
- **Levels.** Wi-Fi, volume and battery have a picture per level, under Breeze's names for them in the icon theme and the Plasma style, so Plasma's own popups follow the real value (`docs/icons.md`, "For the next edition").
- **More names in the icon theme**: Save, Cancel, OK, Undo, Redo, Refresh, Add, Remove, New, Properties, Duplicate, Link, Tags, Switch user, Password, Region, Desktop and others.
- **Back in a pie's hub** is the curved arrow of the controls' Back.
- `folder-cloud` goes back to Breeze's solid folder, as the other folders.

## Tests

- `renderer.glyph_parity`: the 48 files are the chosen drawings; no `folder-*` name but New folder is Ember's; each level's names rise through the pictures, the same in the icon theme and the Plasma style.

## Open points

- Secured or limited networks (`network-wireless-60-locked`) stay Breeze's, with their padlock: Ember has no such drawing. Plasma's network popup shows them for secured networks.
- The Plasma style's battery is drawn from parts and stays Breeze's.

## Interface needs

- tick-tock-timepiece, -table, -notifications and -context-pies use the new names, each in its own `feat/icon-picks`: this pull request first.
