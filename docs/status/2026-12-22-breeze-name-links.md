# Breeze names that mean what an Ember glyph already draws (2026-12-22, branch `feat/breeze-name-links`)

The first step of covering every Breeze icon name with Ember (the maintainer, 2026-12-22): names that need no new drawing.

- **67 names linked** in `icons/freedesktop.txt` (the block at its end): Breeze draws each with the same picture as a name Ember already has, and it means the same; or it is a message sign, the user list, the app launcher or the virtual desktops, which Ember already draws. Names Breeze shares a picture with but that mean something else were left out (an arrow up is not Maximize, an error is not Cancel), and so were app-specific and mirrored (`-rtl`) names.
- `icons/breeze-names.txt` rewritten: the longer names that `delete`, `lock`, `info`, `link` and the others would now hide stay Breeze's.
- **App icons, new rule:** every app Breeze draws gets an Ember drawing (`docs/app-icons.md`); until an app's drawing ships it keeps its own icon.

Test: `renderer.glyph_parity` (every new name is a link to its glyph and is found by name); all 42 pass in the Arch image.

## Open points

- The new drawings come on contact sheets, 16 for the everyday set, 38 for the rest and 4 for app icons; each is shown to the maintainer first.
