// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The gallery's controls in Qt Quick Controls, as KDE's QML apps (System
// Settings, Kirigami apps) draw them with qqc2-desktop-style.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    width: 640
    height: 470
    title: "Qt Quick controls"

    function openMenu() {
        menu.popup(menuButton, 0, menuButton.height)
        menu.currentIndex = 4
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 24

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Label { text: "Check boxes and radios"; font.bold: true }
            CheckBox { text: "checkbutton"; checked: true }
            CheckBox { text: "checkbutton" }
            CheckBox { text: "checkbutton"; tristate: true; checkState: Qt.PartiallyChecked }
            CheckBox { text: "checkbutton"; checked: true; enabled: false }
            CheckBox { text: "checkbutton"; enabled: false }
            RadioButton { text: "radiobutton"; checked: true }
            RadioButton { text: "radiobutton" }
            Label { text: "Switches"; font.bold: true }
            Switch { text: "switch"; checked: true }
            Switch { text: "switch" }
        }

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Label { text: "Buttons"; font.bold: true }
            Button { text: "Button" }
            Button { text: "Default"; Accessible.defaultButton: true }
            Button { text: "Toggled"; checkable: true; checked: true }
            Button { text: "Pressed"; down: true }
            Button { text: "Disabled"; enabled: false }
            RowLayout {
                ToolButton { text: "Icons"; icon.name: "view-list-icons"; display: AbstractButton.TextBesideIcon; checkable: true; checked: true }
                ToolButton { text: "Details"; icon.name: "view-list-details"; display: AbstractButton.TextBesideIcon; checkable: true }
            }
            Button {
                id: menuButton
                text: "Menu"
                onClicked: root.openMenu()
            }
        }

        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Label { text: "Breeze's, 8 px corners"; font.bold: true }
            ComboBox { model: ["Left", "Middle", "Right"] }
            TextField { text: "entry" }
            SpinBox { value: 50 }
            Slider { value: 0.4 }
            ProgressBar { value: 0.5 }
        }
    }

    Menu {
        id: menu
        MenuItem { text: "New window"; icon.name: "window-new" }
        MenuItem { text: "Paste"; icon.name: "edit-paste"; enabled: false }
        MenuSeparator {}
        MenuItem { text: "Icons"; checkable: true; checked: true }
        MenuItem { text: "Hidden files"; checkable: true; checked: true }
        MenuItem { text: "Previews"; checkable: true }
        Menu {
            title: "Sort by"
            MenuItem { text: "Name" }
        }
        MenuSeparator {}
        MenuItem { text: "Properties"; icon.name: "document-properties" }
    }
}
