# Inter in the Ember global theme (2026-12-17, branch `ember-inter`)

Round 33, asked by the integration session after the maintainer's choice of Ember's own controls: Ember sets the artbook's typeface for apps too. Details: `docs/plasma-theme.md`, "Fonts".

## Done

- **The global themes** (Ember and Ember Still) set Inter Medium as the general, menu, toolbar and window title fonts at 11.5 pt, and as the small font at 9 pt (the maintainer, 2026-12-17: the plates' size, Medium for body text). Plasma's font dialog keeps 11.5; kde-gtk-config hands GTK whole points, so GTK apps get 12. The Medium face ships in `fonts-inter` on Debian and Ubuntu, so nothing is synthesized. The fixed-width font stays Plasma's.
- **Plasma 6.6 and 6.7** apply a global theme's fonts only with an `activeFont` key in `[kdeglobals][General]` (fixed in 6.8). The defaults carry it.
- **The follower** (kded module `ticktockgtk`, `gtk/follower/emberfonts.h`):
  - Leaving Ember takes out Ember's fonts that Plasma left in the defaults, so Breeze's Noto Sans comes back; a font the person picked stays.
  - It tells kde-gtk-config and Qt apps about the fonts when Ember is chosen and when it is left. Plasma sends no notice there, so GTK had stayed on Noto Sans.
- **Look and Sound** lines up its volume sliders whatever the font: the names share a column as wide as the widest. At 11.5 pt "Ambiance on the Table" had pushed its slider out of line.
- **Findings at 11.5 pt** (pictures' README):
  - Tick-Tock's own surfaces (pies, lists, the Timepiece, notification pills, the search overlay, the overview, the controls) set their text in pixels, so only the typeface changes.
  - The home pie's aimed Context slice now shows its preview pill.
  - Tray settings' dropdowns still fit ("When it needs attention" needs 170 of 193 px).
  - GTK apps (12 pt) grow by about 20 %.
- **Tests:** `plasma.global_theme` `defaultsSetInter` (11.5 and 9 pt, Medium), `gtk.ember_fonts`.
- **Checked by hand** in a container (Plasma 6.6.7, kde-gtk-config 6.6.4, real kded): every step's Qt and GTK fonts. Pictures and the steps are in the planning folder, `Round-33-pictures/inter/`.

## Open points

- **Decided** (the maintainer, 2026-12-17): 11.5 pt, Medium. The pictures at that size and what no longer fits there are in `Round-33-pictures/inter/`.
- **Not checked:** Plasma 6.8 (read from its code only), the Dell, a real Wayland session.
- Leaving Ember brings back Plasma's fonts, not the person's fonts from before Ember: Plasma drops those when a global theme with fonts is applied.

## Interface needs

None.
