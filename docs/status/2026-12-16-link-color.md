## Links readable on the pills: in review (branch `link-color`)

Round 32: links in a notification's body were dark blue on Ember's dark pill and hard to read.

- **Where the blue came from:** Qt itself. `Text.linkColor` is `#0000ff` unless a component sets it, and it does not follow the palette (Qt 6.12: with `palette.link` set, `linkColor` stays `#0000ff`). The notification pill's body did not set it. On the pill (`#0e1118`) that is 2.20:1, 2.01:1 over a white desktop through the pill's 0.96.
- **`ThemePalette.link` is now the theme's `accent`, solid** (Ember `#ffb23f`), as the Plasma color scheme's link text already was. It was `colors.link`, the chain's link stroke (the accent at 60 %): 4.43:1 on Ember's surface, 4.05:1 at the glass's 0.93 over white, so under WCAG AA. The accent: 10.51:1 on the surface, 8.87:1 at 0.93 over white. The `link` token itself is unchanged and still draws the chain's links.
- **Told from plain text by the underline:** the accent is 1.5:1 against Ember's label, so the color alone does not set a link apart. Qt underlines links in styled text, and tick-tock-notifications' e2e case `links` checks the underline.
- tick-tock-notifications uses it with `linkColor: themePalette.link` on the body (its branch `link-color`). Merge this first: before it, `themePalette.link` is the 60 % stroke and that case fails.
- Other places: home search results and the Timepiece show no links (no styled or rich text, no `linkColor`).
- Test: `renderer.second_theme` `linksAreReadableOnThePill` (the link is Ember's accent, solid, and at least 4.5:1 on the surface: opaque, and at the glass's opacity over a black and a white desktop).
- Open points: Petal, the test theme (not installed), has an accent of 2.9:1 on its light surface, so its links are not readable there. Not checked by the test. Interface needs: none.
