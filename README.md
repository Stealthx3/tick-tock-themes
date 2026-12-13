# tick-tock-themes

Themes and customization for Tick-Tock, the pie-driven shell for KDE Plasma. Release 1, component 11.

Part of the Tick-Tock release 1 candidate: install the [.deb from tick-tock-shell](https://github.com/Stealthx3/tick-tock-shell/releases/tag/v0.1.0-rc.20261212).

The theme format, the default look (Ember) and default sounds, theme packs with sound layers, rearranging and replacing slices, Favorites, and the settings for every component.

**Owns:** The theme format (shared interface).

| | |
|---|---|
| Depends on | tick-tock-pie-engine (geometry and look split), and every component's settings. |
| Builds on | QML theme rendering, KDE's configuration framework (to choose), the freedesktop sound theme. |
| First prototype | A second theme that changes shape, color, texture, animation and sound while slice order and behavior stay the same. |
| Done when | A theme pack works unchanged across components, and no theme can change slice order or behavior. |
| Check first | How much settings editing can be pies; feedback-sound latency. |
| Design sources | Artbook rules 1.13 to 1.20 (pp. 27 to 30); case study pp. 62 and 63; shell settings list. |

## Release 1 candidate, as it runs today

Captured from this repository's main in a nested KWin (Wayland, OpenGL), the same code the [release 1 candidate](https://github.com/Stealthx3/tick-tock-shell/releases/tag/v0.1.0-rc.20261212) ships.

<table>
<tr>
<td colspan="2"><img src="docs/readme/themes-ember-and-petal.png" alt="The same pie with the same slices and the same slice aimed, drawn in two themes: on the left Ember, a dark glass disc with rim ticks and the aimed slice in amber; on the right Petal, the second theme, pastel petals around a light hub."></td>
</tr>
<tr>
<td colspan="2"><sub><b>One pie, two themes.</b> Ember (left), the default look, and Petal (right), the second theme. A theme changes shape, color, texture, animation and sound; slice order and behavior stay the same.</sub></td>
</tr>
<tr>
<td width="55%"><img src="docs/readme/settings-pies.png" alt="The Pies page in System Settings: a pie chooser, form tabs (full pie, fan, half-fan), a live preview of the Table pie beside its slice list with buttons to move, replace, change the icon of or remove each slice, then the context menu and pie size settings."></td>
<td><sub><b>System Settings → Pies.</b> Rearrange and replace a pie's slices per form, with a live preview drawn by the real engine in the active theme.</sub></td>
</tr>
</table>

## Roadmap

Tick-Tock grows one form factor at a time, on the same pie engine. Every release keeps the earlier ones working.

| Release | What it adds | First hardware |
|---|---|---|
| **Release 1** (release candidate now) | The desktop and laptop shell on KDE Plasma 6 (Wayland): the home pie and search, controls inside the pie, context pies, the Timepiece, notifications, the window overview, the Table and widgets, and themes. Mouse, touchpad, keyboard, pen and touch screen. Shipped as a `.deb` for Ubuntu 26.04. | A Linux desktop and a 2016 laptop as the low-end floor |
| **Release 1.5** | Gestures and game controllers on the desktop: shared hold timings, a gesture vocabulary in the input layer, and SDL3 controllers working alongside KWin. | The same machines, plus a desktop controller |
| **Release 2** | PC handhelds: a 10-foot-friendly layout driven by the controls and the touch screen. | Steam Deck |
| **Release 3** | The living room: TV and remote, with a game mode. | A home theater PC |
| **Release 4** | Tablets. | A Linux tablet |
| **Later** | Phones, watches and XR, on thin hosts around the same portable core. | |

Alongside the releases, **Tick-Tock OS** is planned: an Ubuntu 26.04 LTS based distribution with Tick-Tock as its default session, starting after the first package release.

License: GPL-2.0-or-later.

Visibility: public on GitHub (decided 29 Nov 2026) until the project owner says otherwise.
