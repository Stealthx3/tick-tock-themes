# Ember's fonts

Ember's font set (approved 2026-12-16, artbook edition 5.19): **Sora** for display text, the clock at its lightest weight the plates show (ExtraLight); **Figtree** for text; **IBM Plex Mono** for fixed width. All three are under the SIL Open Font License 1.1.

What uses which (draft, branch `feat/font-plates`, from the font plates: artbook 5.20 pp. 33, 34, 37, 45, 56 and the hand-off plates em-fonts-1/2; direction approved by the maintainer on 2026-12-26):

| Where | Font |
| --- | --- |
| The lock screen's large time, and its AM or PM | Sora ExtraLight; AM or PM in Sora Regular (the maintainer, 2026-12-22) |
| Plasma's general, menu and toolbar fonts; small font | Figtree Medium 11.5 pt; 9 pt (the maintainer, 2026-12-26: "11.5 pt Medium") |
| Window titles (KWin; GTK header bars) | Sora SemiBold 11.5 pt |
| Fixed width: Plasma's fixed-width font; Qt and GTK menu shortcuts; the list form's shortcuts and Tick-Tock's other fixed text (`SystemFonts.fixed`) | IBM Plex Mono Regular 10 pt |
| Konsole | IBM Plex Mono, through Ember's Konsole profile (`konsole/TickTockEmber.profile`): Konsole's built-in profile asks fontconfig for "Monospace", not for Plasma's fixed-width font. The GTK theme follower makes it Konsole's default while Ember is chosen, unless the person chose a profile; no fontconfig rule (the maintainer, 2026-12-26) |
| The hub's name of the aimed slice; the lock pie's | Sora SemiBold (`theme.json` `fonts.hub`) |
| Slice labels; the preview pill's name | Figtree Bold (`fonts.label`); icon slices stay uncaptioned (rule 1.3) |
| The line under a name | Figtree Medium (`fonts.detail`) |
| The session splash word, the boot splash name | Sora Light |
| The Timepiece's digital faces (tick-tock-timepiece) | Sora Light (the maintainer, 2026-12-26) |
| The window overview's group names (tick-tock-windows) | Sora Light (the maintainer, 2026-12-26); the list form's header and Tray settings' titles stay in the text face |
| Everything else Tick-Tock draws, the lock and login screens | Figtree, through Plasma's general font or by name |

Everywhere: where Figtree or Sora is not installed, the text keeps Inter (or the system font) as before.

## Where the fonts come from

| Font | Debian 13, Ubuntu 26.04 and 26.10 | Fedora 45 |
| --- | --- | --- |
| Sora | `fonts-sora`, a Recommends | this repository, `fonts/sora/` (`-DTICKTOCK_THEMES_SORA=ON`): ExtraLight, Light, Regular and SemiBold, in `/usr/share/fonts/tick-tock-sora/` |
| Figtree | this repository, `fonts/figtree/` (`TICKTOCK_THEMES_FIGTREE`, on): no distribution packages it | the same |
| IBM Plex Mono | `fonts-ibm-plex`, a Recommends | `ibm-plex-mono-fonts`, a Recommends |

`fonts/sora/` holds four faces unchanged from Ubuntu 26.04's `fonts-sora` (0+git20201221+ds-5, built from https://github.com/sora-xor/sora-font), so both distributions draw the same files. All three families are under the SIL Open Font License 1.1; the license's text is installed beside each folder.

Both are in `/usr/share/fonts`, so fontconfig finds them for every user: the lock screen's greeter (which runs as the person) and SDDM's greeter (which runs as `sddm`) alike. The distributions' fontconfig triggers renew the cache when a package puts fonts there.

## Pick the face by its style name

`fonts-sora`'s files carry wrong weights (OS/2 `usWeightClass` 48 for ExtraLight, 96 for Regular, 160 for Bold), so fontconfig gives every face weight 0, and Qt, asked for Sora at `Font.ExtraLight`, draws **Sora ExtraBold** (seen with Qt 6.10 on Ubuntu 26.04). Asked for the style name `ExtraLight` or `Regular`, it draws the right face. So whatever sets Sora sets `font.styleName`, not `font.weight`. The files here are the same ones, so this holds on Fedora too.

How each place names the face:

- **QML:** `font.styleName` ("ExtraLight", "Light", "SemiBold"), with the weight as well for the fallback font.
- **Plasma's font settings (`defaults.in`):** the style name as the last field of the font string (`QFont::toString()`, `…,1,SemiBold`).
- **C++ (`boot-splash-name`):** `QFont::setStyleName()`.
- **GTK CSS:** the face's own family name, `"Sora SemiBold"`, at normal weight. A weight would pick the wrong face, or make Pango embolden it.
