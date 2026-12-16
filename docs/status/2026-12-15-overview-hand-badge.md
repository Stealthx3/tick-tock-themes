# 2026-12-15 overview-hand-badge: a color for the badge of a group made by hand

For tick-tock-windows (#62, #63), whose badge for such groups has a placeholder color.

**Done**
- Theme format: `overview.handBadge`, optional, read from version 2 documents on; version 3 takes it from Ember. In QML: `ActiveTheme.theme.overview.handBadge`, undefined where a theme has none.
- Ember: #c79bff, the approved overview mockup's purple. Petal: #8b5a9e, a deeper violet, since Ember's has 2.1:1 on its light surface. Both PLACEHOLDERS until the artbook draws the badge.
- Petal now has an `overview` section with this key alone. The tokens windows falls back on for the others are unchanged.
- Contrast, checked by `theHandBadgeReads`: Ember 8.6:1 against the glyph, 7.4:1 on a card, 7.3:1 on its glass over a white desktop; Petal 5.0:1.
- Tests: `core.theme_format` `handBadge`, `renderer.second_theme` `theHandBadgeReads`.

**Open points, for tick-tock-windows and the artbook**
- Ember's fourth `badges` color is the same purple, so an automatic group can get it too. The glyph tells them apart; if color should as well, one of the two has to change in the artbook.
- The overview dims the desktop by 55 %, so over a white wallpaper the badge's edge is weak (1.9:1), as are the other badges (1.6 to 2.5:1). Its glyph still reads.

**Interface needs:** the theme format gains a key (a shared interface, reviewed by tick-tock-shell).
