// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// What is behind Ember's startup dial: its wallpaper, dimmed. Stretched to the
// screen, as Plymouth scales its picture.

import QtQuick

Item {
    Image {
        anchors.fill: parent
        source: "images/wallpaper.svg"
        sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
        fillMode: Image.Stretch
    }
    Rectangle {
        anchors.fill: parent
        color: "#8c080a0e"
    }
}
