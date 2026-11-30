// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The one active theme, for every component that draws a pie or a surface of
// the shell. With no theme setting yet, it is Ember, the default look
// (rule 1.17; shell settings list, "Theme": default Ember).
//
//   PieView { controller: pie; look: ActiveTheme.look }
//
// Components that draw their own surfaces with a SystemPalette use
// ThemePalette in its place, which takes its colors from this theme.

pragma Singleton

import QtQuick

QtObject {
    id: active

    /// What to load: a shipped name, an installed id or a folder.
    /// PLACEHOLDER: always Ember until the shell's Theme setting exists
    /// (shell settings list, "Theme"; docs/status.md).
    property string source: "ember"

    /// The active theme. A theme that does not load leaves the look on Ember.
    readonly property Theme theme: Theme {
        source: active.source
    }

    /// The look for PieView, drawn in the active theme.
    readonly property Component look: Component {
        ThemedLook {
            theme: active.theme
        }
    }
}
