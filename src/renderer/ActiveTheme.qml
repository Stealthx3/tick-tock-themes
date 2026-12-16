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
//   "plasma"    the active Plasma style (PlasmaStyle; docs/plasma-theme.md):
//               its colors (its colors file, else the color scheme through
//               the application palette), and its Tick-Tock extras (metrics,
//               motion, sounds) when it has them, else Ember's.
// A future IceTheme receiver is one more source of this kind.

pragma Singleton

import QtQuick

QtObject {
    id: active

    /// The ThemeSource setting: "ticktock" or "plasma". Changing it switches
    /// live. It follows ticktockrc [Theme] Source (ThemeSettings; the
    /// TICKTOCK_THEME_SOURCE environment variable wins), else "ticktock".
    property string themeSource: ThemeSettings.source
    // The icons follow the source too (iconsource.h).
    onThemeSourceChanged: ThemeSettings.useIconSource(themeSource)
    // Apps in the theme's own icons, in Tick-Tock's own themes only: with the
    // "plasma" source, apps look as Plasma's icon theme draws them.
    readonly property string appIcons: themeSource === "plasma" ? "" : (theme.icons.apps ?? "")
    onAppIconsChanged: ThemeSettings.useAppIcons(appIcons)
    Component.onCompleted: {
        ThemeSettings.useIconSource(themeSource);
        ThemeSettings.useAppIcons(appIcons);
    }
    /// The sources there are, in the order a settings page lists them.
    readonly property var themeSources: ["ticktock", "plasma"]

    /// The "ticktock" source: what to load, a shipped name, an installed id or
    /// a folder. Empty (no theme chosen) is Ember. It follows ticktockrc
    /// [Theme] Name, the shell's Theme setting (shell settings list, "Theme").
    property string source: ThemeSettings.name

    /// The theme `source` names, as loaded; its `errorString` says why it did
    /// not load, for the settings to show.
    readonly property Theme loaded: Theme {
        source: active.source
        // Said once, not silently drawn in Ember (notifications H07: Name=Petal
        // looked like it did nothing; Petal is a test theme, not installed,
        // so it loads only by its folder).
        onLoaded: {
            if (status === Theme.Error && source !== "")
                console.warn("tick-tock-themes: [Theme] Name=" + source + " did not load, so Ember draws:", errorString);
            for (const w of warnings)
                console.warn("tick-tock-themes:", source + ":", w);
        }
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
    /// The active Plasma style's colors as theme tokens: each token is the
    /// color that plays its part, at the alpha Ember gives that token
    /// (PLACEHOLDER mapping, docs/status.md, open point 22).
    readonly property var plasmaColors: {
        const p = PlasmaStyle;
        const ink = p.windowText;
        return {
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
            raised: hex(p.button, 1),
            accentFill: hex(p.highlight, 1),
            attention: hex(p.highlight, 1),
            peekDisc: hex(p.window, 0.9),
            peekRim: hex(ink, 0.22),
            peekGlyph: hex(ink, 1)
        };
    }
    /// The "plasma" source's theme (maintainer decision 16, 2026-12-01): the
    /// active Plasma style's Tick-Tock extras when it has them, else Ember,
    /// with the style's colors laid over either.
    readonly property Theme plasma: Theme {
        source: active.themeSource !== "plasma" ? "" : (PlasmaStyle.extras !== "" ? PlasmaStyle.extras : "ember")
        colorOverride: active.themeSource === "plasma" ? active.plasmaColors : ({})
    }

    /// The active theme: the chosen source's theme, or Ember when there is
    /// none, it does not load or it is refused. Every source is laid over
    /// Ember.
    readonly property Theme theme: themeSource === "plasma" ? (plasma.status === Theme.Ready ? plasma : ember)
                                                            : (loaded.status === Theme.Ready ? loaded : ember)

    /// How far the drawn disc and rim reach past a level's radius, as a
    /// multiple of it: the visible outer radius is `radius * outerRadiusFactor`.
    /// 1 for a theme whose disc stops at the radius. Other surfaces (the search
    /// panel and its ghost ring) size themselves from this.
    readonly property real outerRadiusFactor: theme.shape.disc === "petals" ? 1 : (theme.shape.discOuter ?? 1)

    /// The look for PieView, drawn in the active theme.
    readonly property Component look: Component {
        ThemedLook {
            theme: active.theme
        }
    }
}
