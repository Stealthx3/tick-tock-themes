# Sort by and View (2026-12-18, branch `feat/icon-sort-view`)

For the pie on a folder's empty space (tick-tock-context-pies). The maintainer chose B for both: two arrows, and a window split into panes.

- **`tt-sort`**, also `view-sort` in the icon theme, so Sort by is Ember's in apps too.
- **`tt-view`**, in Tick-Tock only. `view-list-icons`, the name the pie asked for until now, is also the button that shows a folder as icons, beside Details and Compact: there a split window would say the wrong thing, so it stays Breeze's.
- `docs/icons.md` is written again: the tables for the next edition's glyphs now list their freedesktop names.

Test: `renderer.glyph_parity` (the 50 drawings, `view-sort`, and no freedesktop name for View).

## Interface needs

- tick-tock-context-pies: the empty-space pie names `tt-sort` and `tt-view`.
