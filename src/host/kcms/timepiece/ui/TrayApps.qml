// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Workspace → Timepiece → Tray Apps: the Tray settings
// window of plate p. 98 (artbook 5.13; rule 4.15) as a sub-page (maintainer,
// 2026-12-25, answer 8). Every tray app, "(not running)" beside a closed one,
// and app by app:
//   Shows: Always, When it needs attention, Never (an app with none set
//          shows what Plasma's system tray gives it, said in the box);
//   When: Always, Per screen, On a schedule (one choice; maintainer decision
//         40), the row opening its screens or its time ranges in place;
//   In full screen: a switch of its own (rule 4.20).
// The columns and wording are the plate's; the colours are System Settings'
// (Kirigami's theme, which Ember's style sets under the Ember global theme).
// Changes are written on Apply (kcm.trayApps, trayapps.h).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.ScrollViewKCM {
    id: page
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Tray Apps")
    title: i18n("Tray Apps")

    readonly property var tray: kcm.trayApps
    readonly property int rev: tray.revision // re-read on every staged change

    readonly property var visibilities: [
        { value: "always", label: i18n("Always") },
        { value: "attention", label: i18n("When it needs attention") },
        { value: "never", label: i18n("Never") }
    ]
    readonly property var whens: [
        { value: "always", label: i18n("Always") },
        { value: "screens", label: i18n("Per screen") },
        { value: "schedule", label: i18n("On a schedule") }
    ]
    /// The weekday dots' letters, Monday first (plate p. 98).
    readonly property var dayLetters: [i18nc("Monday", "M"), i18nc("Tuesday", "T"), i18nc("Wednesday", "W"),
        i18nc("Thursday", "T"), i18nc("Friday", "F"), i18nc("Saturday", "S"), i18nc("Sunday", "S")]

    // Column widths in the plate's proportions (App takes the rest).
    readonly property real showsWidth: Kirigami.Units.gridUnit * 12
    readonly property real whenWidth: Kirigami.Units.gridUnit * 10
    readonly property real fullWidth: Kirigami.Units.gridUnit * 6
    /// Wide enough for the plate's four columns; narrower, each app takes two
    /// lines (name and full screen, then Shows and When) and the heads go.
    readonly property bool wide: width >= Kirigami.Units.gridUnit * 44

    /// The wording for an inherited visibility (the maintainer, 2026-12-13),
    /// from the reason the Timepiece gives (defaultSource).
    function inheritedLabel(app) {
        switch (app.defaultSource) {
        case "hardware": return i18n("Shown (hardware present)");
        case "no-hardware": return i18n("Hidden (no hardware)");
        case "plasma-shown": return i18n("Shown (Plasma's tray)");
        case "plasma-hidden": return i18n("Hidden (Plasma's tray)");
        case "app-shown": return i18n("Shown (default)");
        case "plasma-rule": return i18n("While active (Plasma's tray)");
        default: return i18n("When it needs attention (default)");
        }
    }
    /// "Screen 1 · DP-1": its number among the connected ones, or its name.
    function screenLabel(name) {
        const i = page.tray.screens.indexOf(name);
        return i < 0 ? name : i18n("Screen %1 · %2", i + 1, name);
    }

    header: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: !page.tray.timepieceRunning
            type: Kirigami.MessageType.Information
            text: i18n("The Timepiece is not running, so only apps with settings of their own are listed.")
        }
        // The column heads.
        RowLayout {
            visible: page.wide
            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.largeSpacing * 2
            Layout.rightMargin: Kirigami.Units.largeSpacing * 2
            spacing: Kirigami.Units.largeSpacing
            Repeater {
                model: [{ t: i18n("App"), w: -1 }, { t: i18n("Shows"), w: page.showsWidth }, { t: i18n("When"), w: page.whenWidth },
                        { t: i18n("In full screen"), w: page.fullWidth }]
                delegate: QQC2.Label {
                    required property var modelData
                    text: modelData.t
                    font.bold: true
                    opacity: 0.7
                    Layout.fillWidth: modelData.w < 0
                    Layout.preferredWidth: modelData.w < 0 ? -1 : modelData.w
                    horizontalAlignment: modelData.w === page.fullWidth ? Text.AlignRight : Text.AlignLeft
                }
            }
        }
    }

    view: ListView {
        id: list
        model: page.tray.apps
        spacing: Kirigami.Units.smallSpacing
        clip: true

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0
            text: i18n("No tray apps")
        }

        delegate: Rectangle {
            id: row
            required property var modelData
            readonly property string key: modelData.key
            readonly property string when: (page.rev, page.tray.when(key))
            objectName: "app-" + key
            width: ListView.view.width
            implicitHeight: body.implicitHeight + Kirigami.Units.largeSpacing * 2
            radius: Kirigami.Units.cornerRadius
            // A row with its screens or ranges open stands out (plate p. 98).
            color: when !== "always" ? Kirigami.Theme.alternateBackgroundColor : "transparent"

            ColumnLayout {
                id: body
                anchors.fill: parent
                anchors.margins: Kirigami.Units.largeSpacing
                anchors.leftMargin: Kirigami.Units.largeSpacing * 2
                anchors.rightMargin: Kirigami.Units.largeSpacing * 2
                spacing: Kirigami.Units.largeSpacing
                GridLayout {
                    Layout.fillWidth: true
                    columns: page.wide ? 4 : 2
                    columnSpacing: Kirigami.Units.largeSpacing
                    rowSpacing: Kirigami.Units.smallSpacing
                    // App: its icon, its name, "(not running)".
                    RowLayout {
                        Layout.row: 0
                        Layout.column: 0
                        Layout.fillWidth: true
                        Layout.minimumWidth: Kirigami.Units.gridUnit * 8
                        spacing: Kirigami.Units.largeSpacing
                        Kirigami.Icon {
                            Accessible.ignored: true
                            source: row.modelData.icon || (row.modelData.status ? "preferences-system" : "application-x-executable")
                            Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                            Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                        }
                        QQC2.Label {
                            text: row.modelData.label
                            font.bold: true
                            elide: Text.ElideRight
                            opacity: row.modelData.running ? 1 : 0.6
                            // Whole unless the column is very narrow (LW-37).
                            Layout.maximumWidth: implicitWidth
                            Layout.minimumWidth: Math.min(implicitWidth, Kirigami.Units.gridUnit * 6)
                        }
                        QQC2.Label {
                            text: row.modelData.running ? "" : i18n("(not running)")
                            opacity: 0.6
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                    QQC2.ComboBox {
                        objectName: "visibility"
                        Accessible.name: i18n("%1: Shows", row.modelData.label)
                        Layout.row: page.wide ? 0 : 1
                        Layout.column: page.wide ? 1 : 0
                        Layout.preferredWidth: page.showsWidth
                        model: page.visibilities.map(v => v.label)
                        // No setting of its own: no choice picked, and the box
                        // says what it inherits.
                        readonly property string own: (page.rev, page.tray.visibility(row.key))
                        currentIndex: page.visibilities.findIndex(v => v.value === own)
                        displayText: currentIndex < 0 ? page.inheritedLabel(row.modelData) : currentText
                        onActivated: index => page.tray.setVisibility(row.key, page.visibilities[index].value)
                    }
                    QQC2.ComboBox {
                        objectName: "when"
                        // A status glyph has no schedule or screens: kept in
                        // place, out of sight, so the columns line up.
                        enabled: !row.modelData.status
                        opacity: row.modelData.status ? 0 : 1
                        Accessible.name: i18n("%1: When", row.modelData.label)
                        Layout.row: page.wide ? 0 : 1
                        Layout.column: page.wide ? 2 : 1
                        Layout.preferredWidth: page.whenWidth
                        model: page.whens.map(w => w.label)
                        currentIndex: page.whens.findIndex(w => w.value === row.when)
                        onActivated: index => page.tray.setWhen(row.key, page.whens[index].value)
                    }
                    Item {
                        Layout.row: 0
                        Layout.column: page.wide ? 3 : 1
                        Layout.preferredWidth: page.wide ? page.fullWidth : full.implicitWidth
                        Layout.alignment: Qt.AlignRight
                        implicitWidth: full.implicitWidth
                        implicitHeight: full.implicitHeight
                        QQC2.Switch {
                            id: full
                            objectName: "fullScreen"
                            enabled: !row.modelData.status
                            opacity: row.modelData.status ? 0 : 1
                            Accessible.name: i18n("%1: In full screen", row.modelData.label)
                            // Without the column heads it says what it is.
                            text: page.wide ? "" : i18n("In full screen")
                            anchors.right: parent.right
                            checked: (page.rev, page.tray.fullScreen(row.key))
                            onToggled: page.tray.setFullScreen(row.key, checked)
                        }
                    }
                }

                // Per screen: its screens as chips, under When.
                ColumnLayout {
                    objectName: "screens"
                    visible: row.when === "screens"
                    Layout.alignment: page.wide ? Qt.AlignRight : Qt.AlignLeft
                    Layout.preferredWidth: page.wide ? page.whenWidth + Kirigami.Units.largeSpacing + page.fullWidth : -1
                    Layout.fillWidth: !page.wide
                    spacing: Kirigami.Units.smallSpacing
                    QQC2.Label { text: i18n("Screens"); opacity: 0.7 }
                    Flow {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing
                        Repeater {
                            model: row.when === "screens" ? (page.rev, page.tray.screensFor(row.key)) : []
                            delegate: QQC2.Button {
                                required property string modelData
                                objectName: "screen-" + modelData
                                Accessible.name: text
                                text: page.screenLabel(modelData)
                                checkable: true
                                checked: (page.rev, page.tray.screenChosen(row.key, modelData))
                                onToggled: page.tray.setScreenChosen(row.key, modelData, checked)
                            }
                        }
                    }
                }

                // On a schedule: its time ranges with weekday dots, under When.
                ColumnLayout {
                    objectName: "schedule"
                    visible: row.when === "schedule"
                    Layout.alignment: page.wide ? Qt.AlignRight : Qt.AlignLeft
                    Layout.preferredWidth: page.wide ? page.showsWidth + page.whenWidth + page.fullWidth + Kirigami.Units.largeSpacing * 2 : -1
                    Layout.fillWidth: !page.wide
                    spacing: Kirigami.Units.smallSpacing
                    QQC2.Label { text: i18n("Time ranges"); opacity: 0.7 }
                    Repeater {
                        model: row.when === "schedule" ? (page.rev, page.tray.ranges(row.key)) : []
                        delegate: RowLayout {
                            id: range
                            required property var modelData
                            required property int index
                            objectName: "range-" + index
                            spacing: Kirigami.Units.largeSpacing
                            // "09:00 – 17:30", each end editable; stored as HH:MM.
                            TimeField {
                                objectName: "from"
                                Accessible.name: i18n("From")
                                text: range.modelData.from
                                onEditingFinished: page.tray.editRange(row.key, range.index, { from: text })
                            }
                            QQC2.Label { text: "–" }
                            TimeField {
                                objectName: "to"
                                Accessible.name: i18n("To")
                                text: range.modelData.to
                                onEditingFinished: page.tray.editRange(row.key, range.index, { to: text })
                            }
                            // The weekday dots, highlighted when chosen.
                            Row {
                                spacing: Kirigami.Units.smallSpacing
                                Repeater {
                                    model: 7
                                    delegate: QQC2.ToolButton {
                                        id: dot
                                        required property int index
                                        readonly property bool chosen: range.modelData.days.indexOf(index + 1) >= 0
                                        objectName: "day-" + (index + 1)
                                        // The whole weekday for screen readers: the
                                        // letters repeat (T, S) (TP-16).
                                        Accessible.name: Qt.locale().dayName((index + 1) % 7)
                                        text: page.dayLetters[index]
                                        checkable: true
                                        checked: chosen
                                        onClicked: page.tray.editRange(row.key, range.index,
                                            { days: chosen ? range.modelData.days.filter(d => d !== index + 1)
                                                           : range.modelData.days.concat([index + 1]) })
                                    }
                                }
                            }
                        }
                    }
                    QQC2.Button {
                        objectName: "addRange"
                        Accessible.name: text
                        text: i18n("Add a Time Range")
                        icon.name: "list-add"
                        flat: true
                        onClicked: page.tray.editRange(row.key, page.tray.ranges(row.key).length, {})
                    }
                }
            }
        }
    }

    /// One end of a time range: 00:00 to 23:59, written as HH:MM.
    component TimeField: QQC2.TextField {
        validator: RegularExpressionValidator { regularExpression: /([01][0-9]|2[0-3]):[0-5][0-9]/ }
        inputMethodHints: Qt.ImhTime
        horizontalAlignment: Text.AlignHCenter
        Layout.preferredWidth: Kirigami.Units.gridUnit * 4
    }
}
