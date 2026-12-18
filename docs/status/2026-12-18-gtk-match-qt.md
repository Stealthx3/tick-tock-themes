# Ember's GTK theme follows its Qt style (2026-12-18, branch `fix/gtk-match-qt`)

The maintainer's rule (2026-12-18): "As a general rule, the accompanying GTK theme should look as close to the qt theme as possible." Where the GTK theme `TickTockEmber` and the Qt style `TickTockEmber` (a QProxyStyle over Breeze, docs/qt-style.md) differ in a control, font, size, corner, spacing or color, GTK follows Qt. One decision was made with the rule: Inter Medium 11.5 pt in GTK apps, as in Qt, instead of GTK's 12. How it works: docs/gtk-theme.md, "Matching the Qt style" and "Fonts".

## How the controls were compared

- `tools/gtk-style-gallery/gallery.py` (new): the controls of `tools/qt-style-gallery` with the same made-up labels, in GTK 3, GTK 4 and libadwaita; `shoot.sh` takes both toolkits' pictures under a fresh X server (Xvfb, openbox without title bars, xcompmgr), Qt through Plasma's platform theme with Ember's colors, fonts and widget style, GTK with the theme and the font the follower writes. The Qt gallery gained a lists column (a tree with a header, a selected row and a scroll bar), a search field, a focused field and a tool tip picture, so both sides show the same things.
- In the `ticktock-dev:ubuntu-plasma` image (Qt 6.10, Breeze 6.6, GTK 3.24, GTK 4.22, libadwaita 1.9, Inter from `fonts-inter`). The pictures are not in the repository (planning folder, `Round-36-pictures/gtk-match-qt/`).
- The font with the real kded and kde-gtk-config 6.6.4 in the same image: before, kde-gtk-config wrote `Inter, Medium 12` to GTK 3's and 4's settings.ini, `~/.gtkrc-2.0` and xsettingsd's file and `Inter Medium 12` to gsettings; with the follower all six read 11.5 a moment later.

## The inventory

| Control | Qt (TickTockEmber) | GTK before | GTK after |
|---|---|---|---|
| Font | Inter Medium 11.5 pt (15 px) | Inter Medium 12 pt (16 px): kde-gtk-config writes `QFont::pointSize()`, rounded | 11.5 pt: the follower writes the exact size after kde-gtk-config (gtk/follower/gtkfontsize.h) |
| Check box | 14 px, outline 60 %, 3 px corners; checked solid amber with a 2 px round-ended tick; partial a dash; disabled amber 40 %, mark 60 % | 16 px; Breeze's thin tick; partial three dots; disabled mark full | 14 px; Qt's tick and dash (`gtk/ember/assets/`); disabled mark 60 % |
| Radio | 14 px ring; chosen a solid dot | the same | unchanged |
| Switch | none in Qt Widgets (Qt Quick: qqc2-desktop-style's own) | the artbook's pill | unchanged (not matchable, below) |
| Button | Breeze's, 8 px corners | Breeze GTK's, 8 px | unchanged |
| Default button (a dialog's OK) | solid amber, dark bold label | a plain button (only `suggested-action` was amber) | solid amber, dark bold label (GTK 3 and 4; libadwaita keeps its own) |
| Toggled button | amber outline and label on a 15 % tint | the same | unchanged |
| Toggled, disabled | tint 8 %, outline 40 %, label 50 % | tint 15 %, label Breeze's gray | as Qt |
| Round toggle, disabled | amber 40 %, label 60 % | full amber, an amber label on it | as Qt |
| Pressed button | the warm dark (amber 12 % over the window), amber rim | the same | unchanged |
| Destructive button | dangerLabel on a 12 % tint, outline 60 %; whole when hovered or focused; pressed 20 % | the same at rest and hovered; focused and pressed as at rest (outline 60 %, tint 12 %) | as Qt |
| Menu plate and rows | rounded 16, hairline 14 %; rows 30 high, 7 px from the edge, 2 px apart; aimed row solid amber, rounded 8, semi-bold dark label | the same | unchanged |
| Menu check box and radio | 14 px, 8 px before the label | GTK 3: 18 px, 6 px before it; GTK 4: 14 px, 6 px | 14 px, 8 px |
| Menu shortcuts | the label at 60 %, disabled 30 % | 55 % (GTK 4: halved again, about 27 %), disabled 21 % | 60 %, disabled 30 % |
| Menu separators | ticks every 10 px, 6 px long ones at 40 % every fifth, 3 px short ones at 15 % between them, 14 px from the plate's edge | short ticks also under the long ones; GTK 3: 13 px from the edge | as Qt |
| Menu section names | small amber capitals (0.8 ×, semi-bold, 1 px apart) at the end of the tick row | GTK 4: the name gray at half strength at the plate's edge; GTK 3 has none | GTK 4: small amber capitals under the ticks, at their start |
| Text field | Breeze's, 8 px corners, caret and text in the text color | 8 px; amber caret | caret in the text color |
| Search field | a line edit with a search icon in the text's color | amber glyph and caret | the text's colors |
| Combo box | Breeze's, 8 px corners; its list a Breeze list | 8 px; GTK 3's list is a menu (Ember's plate) | unchanged (below) |
| Spin box | 8 px corners; arrows stacked at the end | 8 px; − and + side by side | unchanged (below) |
| Slider | groove the text at about 13 %; fill the accent at 70 % with a darker rim; round handle | fill the accent at 50 % with an amber rim; corners 8 px | fill and rim as Qt; Breeze's corners |
| Progress bar | as the slider's groove and fill | as the slider; 8 px | as Qt; Breeze's corners |
| Scroll bar | Breeze's thin slider | Breeze GTK's | unchanged (Breeze GTK draws it as Breeze does) |
| Tabs | the chosen one outlined with an amber top; the others a shade darker than the window (#0c0e14); Breeze's corners on each | the others lighter (the text at 20 %, #393d43); square but the outer ones (3 px) | the others the shade darker; Breeze's corners on each |
| Tool tip | Breeze's, its 5 px corners | 8 px | Breeze GTK's 1.25 mm |
| List and tree selection | solid amber, dark text, square in a tree | the same; 8 px corners where a view draws them rounded | Breeze GTK's 1.25 mm |
| Level bars, OSD tool bars, flow box children, the floating bar | Breeze's corners (where Qt has them at all) | 8 px | Breeze GTK's 1.25 mm |
| Focus ring | Breeze's amber frame on fields and buttons | Breeze GTK's amber border | unchanged |
| Header bars and title bars | KWin's Breeze decoration in the scheme's Header colors (not the style's) | Breeze GTK's header bar in the same colors (gtk-colors.cpp) | unchanged |
| Frames | Breeze's group box: rounded, a centered bold title | GtkFrame: a line with the label at its left | unchanged (below) |

## What GTK cannot match

- **Text weight.** Both draw Inter Medium (Qt at 15 px, GTK now at 15.33 px), but Qt's rasterizer draws light text on Ember's dark colors noticeably heavier than GTK's (cairo and GTK 4's renderer). Not a theme's to change.
- **Spin boxes:** GTK lays its − and + out side by side; Qt's Breeze stacks small arrows. CSS cannot rearrange them.
- **Popover menus (GTK 4, libadwaita)** point an arrow at their button, and a section's name gets its own line under the ticks, at their start; Qt sets it at the end of the tick row. The popover menu lays both out itself.
- **GTK 3's combo box lists** are menus (Ember's plate); Qt's are Breeze lists. Turning them into lists is a widget setting of each app, not CSS.
- **Frames' labels** (GtkFrame) sit at the left of their line; Qt's group boxes center a bold title above a rounded panel. The label's place is a widget property.
- **Switches** stay the artbook's: Qt Widgets has none to follow, and Qt Quick's are qqc2-desktop-style's own, outside Ember's reach.
- **Round toggles at rest** are circles in GTK (`.circular`); in Qt they are Breeze buttons with 8 px corners until toggled. GTK keeps the artbook's circle.
- **libadwaita** keeps its shapes, sizes and its own default button (as before): only Ember's controls (check boxes, radios, switches, menus, buttons' colors) and the font follow.

## Checks

- Build and ctest in `ticktock-dev:ubuntu-plasma`, `debian-plasma` and `arch-plasma` (each with GTK's development files, sassc and Python's cairo added); `GTK_DEBUG=css` raises no warning in GTK 4 (`gtk.gtk4_theme`).
- New test `gtk.font_size`: where kde-gtk-config wrote 11.5 as 12 (in settings.ini's, gtkrc's, xsettingsd's and gsettings' forms) the follower writes 11.5; whole sizes and a GTK font set another way stay; nothing without the files.

## Packaging (tick-tock-shell `debian/`)

- **Build-Depends:** `libglib2.0-dev` (GIO, for gsettings in the follower; already pulled in by GTK's development files where the GTK tests are built).
- **New files:** `/usr/share/themes/TickTockEmber/assets/ember-check-symbolic.svg` and `ember-dash-symbolic.svg` (inside the theme folder already installed).

## Open points

- The pictures, for the maintainer: `Round-36-pictures/gtk-match-qt/` in the planning folder.
- kde-gtk-config's rounding could be fixed upstream (write `pointSizeF()`); then the follower's correction finds nothing to do. Not filed.
- Not checked on the Dell or a real Plasma Wayland session (the portal's settings come from gsettings, which the follower writes).

## Interface needs

None: no shared interface changes.
