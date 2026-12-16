// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A field to type in, as the study draws the password's: a dark pill that
// takes an amber edge while something is typed.

import QtQuick
import "dial/Geometry.js" as Geometry

FocusScope {
    id: field

    required property real unit
    property alias text: input.text
    property string hint: ""
    property bool secret: false
    property bool button: false
    property string buttonLabel: ""
    /// Waiting for an answer: nothing can be typed.
    property bool busy: false
    signal accepted()
    /// The study's light for a password on its way.
    function flash() { light.restart(); }

    readonly property var g: Geometry.login.field
    width: g.width * unit
    height: g.height * unit
    activeFocusOnTab: true

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        antialiasing: true
        color: field.g.fill
        border.width: 2 * field.unit
        border.color: input.text !== "" ? Geometry.login.accent : field.g.edge
    }
    Rectangle {
        id: glow
        anchors.fill: parent
        radius: height / 2
        antialiasing: true
        color: Geometry.login.accent
        opacity: 0
        visible: opacity > 0
        NumberAnimation on opacity { id: light; running: false; from: 0.5; to: 0; duration: Geometry.ms.accept }
    }
    Text {
        visible: input.text === "" && input.preeditText === ""
        anchors.left: input.left
        anchors.verticalCenter: parent.verticalCenter
        width: input.width
        text: field.hint
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Geometry.login.muted
        font: input.font
        Accessible.ignored: true
    }
    TextInput {
        id: input
        focus: true
        readOnly: field.busy
        clip: true
        x: 45 * field.unit
        width: field.width - x - (field.button ? field.height : x)
        anchors.verticalCenter: parent.verticalCenter
        color: Geometry.login.text
        selectionColor: Geometry.login.accent
        selectedTextColor: "#0e1116"
        selectByMouse: true
        echoMode: field.secret ? TextInput.Password : TextInput.Normal
        passwordCharacter: "\u25cf"
        passwordMaskDelay: 0
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | (field.secret ? Qt.ImhSensitiveData | Qt.ImhHiddenText : 0)
        font { family: "Inter"; pixelSize: Math.max(1, field.g.size * field.unit) }
        cursorDelegate: Rectangle {
            width: Math.max(1, 2 * field.unit)
            color: Geometry.login.accent
            visible: input.activeFocus && !input.readOnly
        }
        onAccepted: field.accepted()
        Accessible.role: Accessible.EditableText
        Accessible.name: field.hint
        Accessible.passwordEdit: field.secret
    }
    Rectangle {
        visible: field.button
        width: 48 * field.unit
        height: width
        radius: width / 2
        antialiasing: true
        anchors.right: parent.right
        anchors.rightMargin: (field.height - height) / 2
        anchors.verticalCenter: parent.verticalCenter
        color: input.text !== "" ? Geometry.login.accent : "transparent"
        border.width: 2 * field.unit
        border.color: activeFocus ? Geometry.login.text : (input.text !== "" ? Geometry.login.accent : field.g.edge)
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: field.buttonLabel
        Accessible.onPressAction: field.accepted()
        Keys.onSpacePressed: field.accepted()
        Keys.onReturnPressed: field.accepted()
        Keys.onEnterPressed: field.accepted()
        Image {
            anchors.centerIn: parent
            width: 26 * field.unit
            height: width
            mipmap: true
            source: input.text !== "" ? "images/arrow-dark.png" : "images/arrow.png"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: field.accepted()
        }
    }
}
