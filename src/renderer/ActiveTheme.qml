// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The one active theme, for every component that draws a pie or a surface of
// the shell. With no theme chosen, or one that does not load, it is Ember, the
// default look (rule 1.17; shell settings list, "Theme": default Ember;
// maintainer decision, 2026-11-30).
//
//   PieView { controller: pie; look: ActiveTheme.look }
//
// Components that draw their own surfaces with a SystemPalette use
// ThemePalette in its place, which takes its colors from this theme.
//
// Theme sources (maintainer decision, 2026-11-30; docs/theme-format.md,
// "Theme sources"): the ThemeSource setting picks where the active theme
// comes from, and every source is laid over Ember like a version 3 theme.
//   "ticktock"  Tick-Tock's own themes: `source` names one (the default).
//   "plasma"    the desktop's Plasma color scheme and accent, through the
//               application palette (the KDE platform theme keeps it in step
//               with kdeglobals); Ember gives everything else.
// A future IceTheme receiver is one more source of this kind.

pragma Singleton

import QtQuick

QtObject {
    id: active

    /// The ThemeSource setting: "ticktock" or "plasma". Changing it switches
    /// live. The shell's settings will set it; until then it starts from the
    /// TICKTOCK_THEME_SOURCE environment variable, else "ticktock".
    property string themeSource: ModuleInfo.environmentThemeSource
    /// The sources there are, in the order a settings page lists them.
    readonly property var themeSources: ["ticktock", "plasma"]

    /// The "ticktock" source: what to load, a shipped name, an installed id or
    /// a folder. Empty (no theme chosen) is Ember. The shell's Theme setting
    /// sets it (shell settings list, "Theme").
    property string source: ""

    /// The theme `source` names, as loaded; its `errorString` says why it did
    /// not load, for the settings to show.
    readonly property Theme loaded: Theme {
        source: active.source
    }
    /// Ember, the default, complete theme (maintainer decision, 2026-11-30).
    readonly property Theme ember: Theme {
        source: "ember"
    }

    // ---- the "plasma" source ----
    function hex(c, alpha) {
        const two = v => ("0" + Math.round(Math.max(0, Math.min(1, v)) * 255).toString(16)).slice(-2);
        return "#" + two(c.r) + two(c.g) + two(c.b) + two(alpha === undefined ? c.a : alpha);
    }
    /// The desktop's colors as a version 3 theme: each token is the palette
    /// color that plays its part, at the alpha Ember gives that token
    /// (PLACEHOLDER mapping, docs/status.md). Shape, texture, motion and sound
    /// stay Ember's.
    readonly property string plasmaDocument: {
        const p = DesktopPalette;
        const ink = p.windowText;
        return JSON.stringify({
            format: "org.ticktock.theme",
            version: 3,
            id: "org.kde.plasma.colors",
            name: "Plasma colors",
            description: "The desktop's Plasma color scheme and accent over Ember's shape, motion and sound.",
            colors: {
                surface: hex(p.window, 1),
                surfaceEdge: hex(ink, 0.10),
                fill: hex(ink, 0.043),
                fillEdge: hex(ink, 0.07),
                label: hex(ink, 1),
                labelMuted: hex(ink, 0.6),
                accent: hex(p.highlight, 1),
                accentLabel: hex(p.highlightedText, 1),
                hub: hex(p.base, 1),
                hubEdge: hex(ink, 0.12),
                hubLabel: hex(p.text, 1),
                tick: hex(ink, 0.55),
                tickMinor: hex(ink, 0.18),
                flash: hex(Qt.tint(p.highlight, Qt.rgba(1, 1, 1, 0.75)), 1),
                link: hex(p.highlight, 0.6),
                raised: hex(p.button, 1)
            }
        });
    }
    readonly property Theme plasma: Theme {
        document: active.themeSource === "plasma" ? active.plasmaDocument : ""
    }

    /// The active theme: the chosen source's theme, or Ember when there is
    /// none, it does not load or it is refused. Every source is laid over
    /// Ember.
    readonly property Theme theme: themeSource === "plasma" ? (plasma.status === Theme.Ready ? plasma : ember)
                                                            : (loaded.status === Theme.Ready ? loaded : ember)

    /// The look for PieView, drawn in the active theme.
    readonly property Component look: Component {
        ThemedLook {
            theme: active.theme
        }
    }
}
