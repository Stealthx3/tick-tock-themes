# Inter in the Ember global theme (2026-12-17, branch `ember-inter`)

Round 33, asked by the integration session after the maintainer's choice of Ember's own controls: Ember sets the artbook's typeface for apps too. Details: `docs/plasma-theme.md`, "Fonts".

## Done

- **The global themes** (Ember and Ember Still) set Inter as the general, menu, toolbar and window title fonts at 10 pt, and as the small font at 8 pt, regular. These are Plasma's own sizes and weight. The fixed-width font stays Plasma's.
- **Plasma 6.6 and 6.7** apply a global theme's fonts only with an `activeFont` key in `[kdeglobals][General]` (fixed in 6.8). The defaults carry it.
- **The follower** (kded module `ticktockgtk`, `gtk/follower/emberfonts.h`):
  - Leaving Ember takes out Ember's fonts that Plasma left in the defaults, so Breeze's Noto Sans comes back; a font the person picked stays.
  - It tells kde-gtk-config and Qt apps about the fonts when Ember is chosen and when it is left. Plasma sends no notice there, so GTK had stayed on Noto Sans.
- **Tests:** `plasma.global_theme` `defaultsSetInter`, `gtk.ember_fonts`.
- **Checked by hand** in a container (Plasma 6.6.7, kde-gtk-config 6.6.4, real kded): every step's Qt and GTK fonts. Pictures and the steps are in the planning folder, `Round-33-pictures/inter/`.

## Open points

- **For the maintainer:** the pictures; Plasma's 10 pt or the plates' about 11.5 pt; regular, or the artbook's 500 for body text.
- **Not checked:** Plasma 6.8 (read from its code only), the Dell, a real Wayland session.
- Leaving Ember brings back Plasma's fonts, not the person's fonts from before Ember: Plasma drops those when a global theme with fonts is applied.

## Interface needs

None.
