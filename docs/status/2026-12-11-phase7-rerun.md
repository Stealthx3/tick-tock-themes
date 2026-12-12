# 2026-12-11 phase7-rerun: Phase 7, second pass

Phase 7 re-proved on main after the 2026-12-06 audit (brief: Phase-7-rerun-brief-2026-12-11).

**Done**
- 7.6: `docs/exit-check.md` re-run row by row on the Dell, main e8a4766 against the pinned pie engine (3d948ba): 20 of 20 ctest targets pass. Two compiler warnings from that build are fixed. Two rows added: the list form and the accessibility of what changed.
- 7.1: everything new since 12-06 has a role and a name (`docs/accessibility.md`, "Second pass"). Two gaps fixed:
  - A list row dropped a slice's badge from what is read; it now reads it, as a pie slice does.
  - The Pies preview's dims were visual only. Each slice row now says "Dimmed in the live pie: <reason>".
  - Tests: `second_theme::aListIsReadAsAMenu`, plus a step in `settings_pies::thePreviewDimsWhatTheLivePieDims`.
- 7.5: the artbook walk's touched rows re-checked against edition 5.17:
  - **Node size:** fixed in the engine (40/220 of the radius).
  - **The list against its plate (p. 60):** the submenu chevron moves to the row's right edge (fixed here, tested in `theListFormIsDrawn`). The rest still differs; see open points.
  - **Sounds:** a new rule 1.18 section, clause by clause.
- 7.2: not applicable (themes owns no process).

**Open points**
- The themed list as drawn on p. 60 needs a header with its tick row, tick-row separators with the section's name, row icons, check boxes and radio dots, and shortcuts. The header, separator rows and shortcuts need the pie engine's list layout and menu model, so this needs an owner pairing: pie engine and themes.
- The duck level under playing media has no value in the design.

**Hand checks for the maintainer's sheet**
- Re-listen to the re-voiced sounds (row 11).
- Theme pack across components (row 2).
- Widget card and tiling outline (row 7).
- Tab through each settings page with Orca: on the Pies page, a dimmed slice's row says so.

**Interface needs:** none.
