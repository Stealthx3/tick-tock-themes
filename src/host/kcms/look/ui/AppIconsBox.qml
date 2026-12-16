// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// "Ember's app icons": the Tick-Tock theme's own icons for apps (theme format
// "icons"), in the pies, search and everywhere else Tick-Tock draws an app. On
// by default; off, every app shows the icon it came with. It does not change
// Plasma's icon theme. Loaded by path, as AppColorsBox.

import QtQuick
import QtQuick.Controls as QQC2
import org.ticktock.themes

QQC2.CheckBox {
    id: box
    /// The page's [Theme] settings (Source, Name, AppIcons).
    property var settings

    Theme {
        id: theme
        source: box.settings && String(box.settings.Name ?? "") !== "" ? box.settings.Name : "ember"
    }

    visible: settings ? settings.Source === 0 && (theme.icons.apps ?? "") !== "" : false
    text: i18nc("%1 is the theme's name, such as Ember", "%1's app icons", theme.name)
    Accessible.name: text
    checked: settings ? settings.AppIcons : true
    onToggled: settings.AppIcons = checked
    QQC2.ToolTip.visible: hovered
    QQC2.ToolTip.delay: Application.styleHints.mousePressAndHoldInterval
    QQC2.ToolTip.text: i18nc("%1 is the theme's name, such as Ember", "%1's icons for apps that have one, and for your default browser, mail app and so on.", theme.name)
}
