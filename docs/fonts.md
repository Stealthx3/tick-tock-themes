# Ember's fonts

Ember's font set (approved 2026-12-16, artbook edition 5.19): **Sora** for display text, the clock at its lightest weight the plates show (ExtraLight); **Figtree** for text; **IBM Plex Mono** for fixed width. All three are under the SIL Open Font License 1.1.

What uses which today:

| Where | Font | Decided |
| --- | --- | --- |
| The lock screen's large time, and its AM or PM | Sora ExtraLight; AM or PM in Sora Regular | the maintainer, 2026-12-22 |
| Everything else on the lock screen, the login screen, Plasma's fonts (`docs/plasma-theme.md`) | Inter | 2026-12-17; the set's other roles are not decided yet |

## How Sora gets there

| Distribution | Sora from | |
| --- | --- | --- |
| Debian 13, Ubuntu 26.04 and 26.10 | `fonts-sora` | a Recommends of the package, as `fonts-inter` |
| Fedora 45 | this repository, `fonts/sora/` | Fedora has no Sora package: `-DTICKTOCK_THEMES_SORA=ON` installs the two faces the clock uses, with the license, in `/usr/share/fonts/tick-tock-sora/` |

`fonts/sora/` holds Sora ExtraLight and Regular, unchanged from Ubuntu 26.04's `fonts-sora` (0+git20201221+ds-5, built from https://github.com/sora-xor/sora-font), so both distributions draw the same files. The option is off by default.

Both are in `/usr/share/fonts`, so fontconfig finds them for every user: the lock screen's greeter (which runs as the person) and SDDM's greeter (which runs as `sddm`) alike. The distributions' fontconfig triggers renew the cache when a package puts fonts there.

## Pick the face by its style name

`fonts-sora`'s files carry wrong weights (OS/2 `usWeightClass` 48 for ExtraLight, 96 for Regular, 160 for Bold), so fontconfig gives every face weight 0, and Qt, asked for Sora at `Font.ExtraLight`, draws **Sora ExtraBold** (seen with Qt 6.10 on Ubuntu 26.04). Asked for the style name `ExtraLight` or `Regular`, it draws the right face. So whatever sets Sora sets `font.styleName`, not `font.weight`. The files here are the same ones, so this holds on Fedora too.
