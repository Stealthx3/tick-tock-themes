# Tick-Tock's pages in one section of System Settings (2026-12-31, branch `feat/settings-own-section`)

The maintainer asked for all Tick-Tock settings to be together in their own space in System Settings, instead of spread over Plasma's categories. This reverses the placement of the 2026-12-25 plan (phase 4); the rest of that plan stays: values shared with Plasma, pages hidden outside the Tick-Tock session, the Tray Apps sub-page, plain page names.

## Done

- All seven pages name the `ticktock` category, in this order: Pies (10), Timepiece (20), Table (30), Tick-Tock Notifications (40), Pie Input (50), Pie Animations (60), Tick-Tock Sounds (70). Names and plugin ids are unchanged, so links to a page still land.
- **The section is the last group in the side list, the maintainer's choice.** Its weight stays 200: Plasma's own top-level categories go from 10 to 100 on Plasma 6.6, 6.7 and 6.8 (read from systemsettings' branches), and one without a weight counts as 100.
- Its icon is Ember's Tick-Tock glyph (`tt-ticktock`) instead of the placeholder. System Settings' side list draws no icon on a section's heading.
- Tests: `host.settings_placement` checks that every `kcm_*` in the sources names `ticktock`, their order, and that the section is top level at weight 200. The page tests expect the new category.
- Docs: `settings-conventions.md` (the new rule, and that the position is not to be moved), `settings-map.md`, `pie-layouts.md`.

Checked in the Arch image (Plasma 6.8.4), in a headless System Settings of 1100x750: the section is last with all seven pages, `systemsettings kcm_ticktock_*` opens each one, `--args tray-apps kcm_ticktock_timepiece` opens Tray Apps, a search finds the pages under Tick-Tock, and without `TICKTOCK_SESSION=1` neither the pages nor the section show. Pictures for the maintainer are kept outside the repository. Not run: Plasma 6.6 and 6.7 (their code and categories were read), and KRunner (it matches a page's name and keywords, which are unchanged, and does not look at the category).

## Next

The other repositories' comments and docs that name the old places (home-search, timepiece, table, notifications).

## Open points

None.

## Interface needs

None. The installed files are the same.
