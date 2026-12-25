// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The sessions to choose from, above their pill.

import QtQuick
import "dial/Geometry.js" as Geometry

FocusScope {
    id: menu

    required property real unit
    property bool still: false
    /// An Instantiator of objects with a `label`.
    property var entries
    property int current: 0
    /// Its lower left corner.
    property point anchor
    property string title: ""
    signal chosen(int index)
    signal closed()

    function open() {
        list.currentIndex = current;
        visible = true;
        list.forceActiveFocus();
    }
    function close() {
        visible = false;
        closed();
    }
    function choose(index) {
        chosen(index);
        close();
    }

    visible: false
    opacity: visible ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: 120 } }
    Keys.onEscapePressed: close()

    MouseArea {
        anchors.fill: parent
        onClicked: menu.close()
    }
    Rectangle {
        readonly property real row: Geometry.login.pill.height * menu.unit
        readonly property real pad: 8 * menu.unit
        width: Math.min(460 * menu.unit, menu.width - 2 * x)
        height: Math.min(list.count * row, menu.anchor.y - 40 * menu.unit) + 2 * pad
        x: menu.anchor.x
        y: menu.anchor.y - height - pad
        radius: row / 2
        antialiasing: true
        color: Geometry.login.avatar.fill
        border.width: 2 * menu.unit
        border.color: Geometry.login.field.edge
        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: parent.pad
            clip: true
            model: menu.entries ? menu.entries.count : 0
            Accessible.role: Accessible.List
            Accessible.name: menu.title
            Keys.onReturnPressed: menu.choose(currentIndex)
            Keys.onEnterPressed: menu.choose(currentIndex)
            Keys.onSpacePressed: menu.choose(currentIndex)
            Keys.onTabPressed: menu.close()
            delegate: Rectangle {
                id: entry
                required property int index
                readonly property string label: menu.entries.objectAt(index) ? menu.entries.objectAt(index).label : ""
                width: ListView.view.width
                height: Geometry.login.pill.height * menu.unit
                radius: height / 2
                antialiasing: true
                color: ListView.isCurrentItem ? "#33ffb23f" : "transparent"
                Accessible.role: Accessible.ListItem
                Accessible.name: label
                Accessible.selected: index === menu.current
                Accessible.onPressAction: menu.choose(index)
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    x: 22 * menu.unit
                    width: parent.width - 2 * x
                    text: entry.label
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: entry.index === menu.current ? Geometry.login.accent : Geometry.login.text
                    font { family: Qt.fontFamilies().indexOf("Figtree") >= 0 ? "Figtree" : "Inter"; pixelSize: Math.max(1, Geometry.login.pill.size * menu.unit) }
                    Accessible.ignored: true
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: list.currentIndex = entry.index
                    onClicked: menu.choose(entry.index)
                }
            }
        }
    }
}
