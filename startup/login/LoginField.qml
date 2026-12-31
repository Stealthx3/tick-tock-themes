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
    /// What is typed can be shown: an eye beside it, once there is something
    /// (the lock screen; a PLACEHOLDER).
    property bool revealable: false
    property bool revealed: false
    property string revealLabel: ""
    /// An answer is awaited, or it was no (the lock screen): only how it looks.
    property bool checking: false
    property bool wrong: false
    signal accepted()
    /// Every key, before the field has it: one that is accepted never arrives.
    signal keyPressed(var event)
    /// Somebody chose to type here: a press on the field (not on its buttons),
    /// or Tab from elsewhere. Not where the program moved the focus here, which
    /// it does with focusText(), nor where the window has it again.
    /// It comes as the press begins: KWin can bring its keyboard up under the
    /// finger, and then the field moves away and the press never ends as a tap.
    signal selected()
    readonly property bool pressed: area.pressed || tap.pressed
    /// The button takes the focus: the field must not have it when the program
    /// ends (QTBUG-55460).
    function release() { go.forceActiveFocus(); }
    /// What is typed goes here. (The field's own forceActiveFocus() leaves the
    /// focus on the button where that had it.)
    function focusText() {
        input.byItself = true;
        input.forceActiveFocus();
        input.byItself = false;
    }
    /// Types it, where the cursor is.
    function insert(text) { input.insert(input.cursorPosition, text); }
    /// The study's light for a password on its way.
    function flash() { light.restart(); }

    readonly property var g: Geometry.login.field
    width: g.width * unit
    height: g.height * unit
    opacity: enabled || wrong ? 1 : 0.6

    MouseArea {
        id: area
        // All of the pill is the field, also beside and above the text.
        anchors.fill: parent
        onPressed: {
            field.focusText();
            field.selected();
        }
    }
    Rectangle {
        anchors.fill: parent
        radius: height / 2
        antialiasing: true
        color: field.g.fill
        border.width: 2 * field.unit
        border.color: field.wrong ? Geometry.lock.wrong : (input.text !== "" && !field.checking ? Geometry.login.accent : field.g.edge)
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
        // Not the whole field: that would send Shift+Tab from a button back to
        // the button.
        activeFocusOnTab: true
        readOnly: field.busy
        clip: true
        x: 45 * field.unit
        width: field.width - x - (field.button ? field.height : x) - (eye.visible ? eye.width : 0)
        anchors.verticalCenter: parent.verticalCenter
        color: field.checking ? Geometry.login.muted : Geometry.login.text
        selectionColor: Geometry.login.accent
        selectedTextColor: "#0e1116"
        selectByMouse: true
        echoMode: field.secret && !field.revealed ? TextInput.Password : TextInput.Normal
        passwordCharacter: "\u25cf"
        passwordMaskDelay: 0
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | (field.secret ? Qt.ImhSensitiveData | Qt.ImhHiddenText : 0)
        font { family: Qt.fontFamilies().indexOf("Figtree") >= 0 ? "Figtree" : "Inter"; pixelSize: Math.max(1, field.g.size * field.unit) }
        cursorDelegate: Rectangle {
            width: Math.max(1, 2 * field.unit)
            color: Geometry.login.accent
            visible: input.activeFocus && !input.readOnly
        }
        onAccepted: field.accepted()
        onTextChanged: if (text === "") field.revealed = false
        Keys.onPressed: event => field.keyPressed(event)
        property bool byItself: false
        property bool leftWithTheWindow: false
        onActiveFocusChanged: {
            if (!activeFocus)
                leftWithTheWindow = !Window.active;
            else if (!byItself && !leftWithTheWindow && !field.pressed)
                field.selected(); // with Tab
        }
        TapHandler {
            id: tap
            onPressedChanged: if (pressed) field.selected()
        }
        Accessible.role: Accessible.EditableText
        Accessible.name: field.hint
        Accessible.passwordEdit: field.secret
    }
    Item {
        id: eye
        visible: field.revealable && input.text !== ""
        width: 44 * field.unit
        height: field.height
        anchors.right: go.left
        activeFocusOnTab: true
        Accessible.role: Accessible.CheckBox
        Accessible.name: field.revealLabel
        Accessible.checked: field.revealed
        Accessible.onPressAction: toggle()
        Keys.onSpacePressed: toggle()
        function toggle() { field.revealed = !field.revealed; }
        Image {
            anchors.centerIn: parent
            width: 28 * field.unit
            height: width
            mipmap: true
            opacity: eye.activeFocus ? 1 : 0.6
            source: field.revealed ? "images/eye-off.png" : "images/eye.png"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: eye.toggle()
        }
    }
    Rectangle {
        id: go
        visible: field.button
        width: 48 * field.unit
        height: width
        radius: width / 2
        antialiasing: true
        anchors.right: parent.right
        anchors.rightMargin: (field.height - height) / 2
        anchors.verticalCenter: parent.verticalCenter
        readonly property bool bright: input.text !== "" && !field.checking && !field.wrong
        color: bright ? Geometry.login.accent : "transparent"
        border.width: 2 * field.unit
        border.color: activeFocus && !field.checking ? Geometry.login.text : (bright || field.checking ? Geometry.login.accent : field.g.edge)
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
            visible: !field.checking
            source: go.bright ? "images/arrow-dark.png" : "images/arrow.png"
        }
        Repeater {
            // A small dial in its place while an answer is awaited.
            model: field.checking ? 13 : 0
            Rectangle {
                required property int index
                readonly property bool hand: index === 12
                antialiasing: true
                width: (hand ? 3 : 2) * field.unit
                height: (hand ? 13 : 4) * field.unit
                radius: width / 2
                color: Geometry.login.accent
                opacity: hand ? 1 : 0.6
                x: go.width / 2 - width / 2
                y: hand ? go.height / 2 - height + width / 2 : 6 * field.unit
                transform: Rotation {
                    origin.x: width / 2
                    origin.y: go.height / 2 - y
                    angle: hand ? 135 : 30 * index
                }
            }
        }
        MouseArea {
            anchors.fill: parent
            onClicked: field.accepted()
        }
    }
}
