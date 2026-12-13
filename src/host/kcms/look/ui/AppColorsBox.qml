// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// "Ember also sets dark colors for apps": the app colors the Tick-Tock theme
// asks for (theme format "appearance"), applied when the person picks the
// theme here, never at login, and only with this box on (on by default). Loaded
// by path, so a page without Tick-Tock's themes module shows no box.

import QtQuick
import QtQuick.Controls as QQC2
import org.ticktock.themes

QQC2.CheckBox {
    id: box
    /// The page's [Theme] settings (Source, Name, AppColors).
    property var settings
    /// The module, which applies the colors on Apply (LookModule).
    property var module

    readonly property bool ticktock: settings ? settings.Source === 0 : false
    readonly property var appearance: theme.appearance
    readonly property string scheme: ticktock ? (appearance.colorScheme ?? "") : ""

    Theme {
        id: theme
        source: box.settings && String(box.settings.Name ?? "") !== "" ? box.settings.Name : "ember"
    }

    visible: scheme !== ""
    text: appearance.mode === "light" ? i18n("%1 also sets light colors for apps", theme.name) : i18n("%1 also sets dark colors for apps", theme.name)
    Accessible.name: text
    checked: settings ? settings.AppColors : true
    onToggled: settings.AppColors = checked
    // The module learns the scheme whenever either is known (the Loader sets
    // the module after the theme may already have loaded).
    onSchemeChanged: if (module) module.appColorScheme = scheme
    onModuleChanged: if (module) module.appColorScheme = scheme
}
