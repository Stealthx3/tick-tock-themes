// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A button in the bottom row: the study's session pill, with a text or an icon.

import QtQuick
import "dial/Geometry.js" as Geometry

Rectangle {
    id: pill

    required property real unit
    property string text: ""
    property string icon: ""
    /// What it is called, where the text is not enough.
    property string label: text
    property real maximumWidth: Infinity
    signal clicked()

    readonly property var g: Geometry.login.pill
    height: g.height * unit
    implicitWidth: icon !== "" ? height : Math.max(height, caption.implicitWidth + 60 * unit)
    width: Math.max(height, Math.min(maximumWidth, implicitWidth))
    radius: height / 2
    antialiasing: true
    color: mouse.pressed ? "#ff2a303b" : (mouse.containsMouse ? "#f01d222b" : Geometry.login.field.fill)
    border.width: 2 * unit
    border.color: activeFocus ? Geometry.login.accent : "transparent"
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: clicked()
    Keys.onSpacePressed: clicked()
    Keys.onReturnPressed: clicked()
    Keys.onEnterPressed: clicked()

    Text {
        id: caption
        visible: pill.icon === ""
        anchors.verticalCenter: parent.verticalCenter
        x: 30 * pill.unit
        width: pill.width - 2 * x
        text: pill.text
        textFormat: Text.PlainText
        elide: Text.ElideRight
        horizontalAlignment: implicitWidth < width ? Text.AlignHCenter : Text.AlignLeft
        color: Geometry.login.text
        font { family: Qt.fontFamilies().indexOf("Figtree") >= 0 ? "Figtree" : "Inter"; pixelSize: Math.max(1, pill.g.size * pill.unit) }
        Accessible.ignored: true
    }
    Image {
        visible: pill.icon !== ""
        anchors.centerIn: parent
        width: 28 * pill.unit
        height: width
        mipmap: true
        source: pill.icon
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        onClicked: pill.clicked()
    }
}
