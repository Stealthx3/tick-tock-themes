// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Qt's on-screen keyboard, where it is installed (Main.qml).

import QtQuick
import QtQuick.VirtualKeyboard

InputPanel {
    id: panel
    property bool shown: false
    /// Its own key to hide it was pressed.
    signal dismissed()
    active: shown && Qt.inputMethod.visible
    visible: shown
    onShownChanged: shown ? Qt.inputMethod.show() : Qt.inputMethod.hide()
    Connections {
        target: Qt.inputMethod
        function onVisibleChanged() {
            if (!Qt.inputMethod.visible && panel.shown)
                panel.dismissed();
        }
    }
}
