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

pragma Singleton

import QtQuick

QtObject {
    id: active

    /// What to load: a shipped name, an installed id or a folder. Empty (no
    /// theme chosen) is Ember. The shell's Theme setting sets it (shell
    /// settings list, "Theme"); until then it stays empty.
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
    /// The active theme: the loaded one, or Ember when there is no source or
    /// it does not load. A version 3 theme takes what it leaves out from Ember.
    readonly property Theme theme: loaded.status === Theme.Ready ? loaded : ember

    /// The look for PieView, drawn in the active theme.
    readonly property Component look: Component {
        ThemedLook {
            theme: active.theme
        }
    }
}
