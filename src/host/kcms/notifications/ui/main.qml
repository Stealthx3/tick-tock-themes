// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Apps & Windows → Tick-Tock Notifications, beside Plasma's
// Notifications (shell settings list, "Do not disturb", "Notification hide
// delay"; rules 6.2, 6.3, 6.8). The hide delay for every app, Do not disturb
// and each app's popups are Plasma's own since 2026-12-25 (shared with the
// Plasma session); this page keeps what Plasma has no setting for: the daily
// Do not disturb hours and a hide delay per app.

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Tick-Tock Notifications")

    readonly property var notifications: kcm.settings("notificationssettings.kcfg")
    readonly property bool installed: kcm.has("notificationssettings.kcfg", "DoNotDisturbHours")

    /// The settings list's choices (rule 6.2).
    readonly property var delays: [
        { id: "3", label: i18n("3 seconds") },
        { id: "5", label: i18n("5 seconds") },
        { id: "8", label: i18n("8 seconds") },
        { id: "10", label: i18n("10 seconds") },
        { id: "15", label: i18n("15 seconds") },
        { id: "30", label: i18n("30 seconds") },
        { id: "60", label: i18n("1 minute") },
        { id: "until-dismissed", label: i18n("Until dismissed") }
    ]

    component TimeField: QQC2.TextField {
        // 00:00 to 23:59; anything else is not accepted.
        validator: RegularExpressionValidator { regularExpression: /([01][0-9]|2[0-3]):[0-5][0-9]/ }
        inputMethodHints: Qt.ImhTime
        Layout.preferredWidth: Kirigami.Units.gridUnit * 4
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: !root.installed
            type: Kirigami.MessageType.Information
            text: i18n("Tick-Tock's notifications are not installed, so their settings are not shown.")
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true
            visible: root.installed

            // Plasma's own: the hide delay for every app, Do not disturb, and
            // whether each app shows popups.
            QQC2.Button {
                Accessible.name: i18n("Change the hide delay, Do not disturb and each app's popups, in Notifications")
                Kirigami.FormData.label: i18n("Hide after, Do not disturb:")
                text: i18n("Notifications…")
                icon.name: "preferences-desktop-notification-bell"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_notifications")
            }
            QQC2.Label {
                text: i18n("Aiming at a notification, or an open pie, pauses the countdown. Calls stay until answered.")
                opacity: 0.7
                wrapMode: Text.Wrap
                Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            }

            // Do not disturb hours: "HH:MM-HH:MM" daily; empty is off.
            RowLayout {
                id: hours
                Kirigami.FormData.label: i18n("Every day:")
                visible: root.installed && kcm.has("notificationssettings.kcfg", "DoNotDisturbHours")
                readonly property var span: visible ? String(root.notifications.DoNotDisturbHours).split("-") : [""]
                readonly property bool on: span.length === 2
                function set(from, to) {
                    root.notifications.DoNotDisturbHours = from + "-" + to;
                }
                QQC2.CheckBox {
                    Accessible.name: text
                    text: i18n("Do not disturb from")
                    checked: hours.on
                    onToggled: root.notifications.DoNotDisturbHours = checked ? "22:00-07:00" : ""
                }
                TimeField {
                    Accessible.name: i18n("Do not disturb starts")
                    enabled: hours.on
                    text: hours.on ? hours.span[0] : ""
                    onEditingFinished: hours.set(text, hours.span[1])
                }
                QQC2.Label { text: i18n("to") }
                TimeField {
                    Accessible.name: i18n("Do not disturb ends")
                    enabled: hours.on
                    text: hours.on ? hours.span[1] : ""
                    onEditingFinished: hours.set(hours.span[0], text)
                }
            }

            // An app's own delay (rule 6.2: "an override per app").
            ColumnLayout {
                Kirigami.FormData.label: i18n("Per app:")
                Repeater {
                    model: kcm.appDelays
                    delegate: RowLayout {
                        id: row
                        required property var modelData
                        readonly property string appName: kcm.application(modelData.id).name ?? modelData.id
                        QQC2.Label { text: row.appName }
                        QQC2.ComboBox {
                            Accessible.name: i18n("Hide notifications from %1 after", row.appName)
                            model: root.delays.map(d => d.label)
                            implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                            currentIndex: Math.max(0, root.delays.findIndex(d => d.id === row.modelData.delay))
                            onActivated: index => kcm.setAppDelay(row.modelData.id, root.delays[index].id)
                        }
                        QQC2.ToolButton {
                            Accessible.name: text
                            icon.name: "list-remove"
                            display: QQC2.AbstractButton.IconOnly
                            text: i18n("Use Plasma's delay for %1", row.appName)
                            QQC2.ToolTip.text: text
                            QQC2.ToolTip.visible: hovered
                            onClicked: kcm.setAppDelay(row.modelData.id, "")
                        }
                    }
                }
                QQC2.ComboBox {
                    Accessible.name: i18n("Add an app with its own delay")
                    readonly property var apps: root.installed ? kcm.applications().filter(a => !kcm.appDelays.some(d => d.id === a.id)) : []
                    model: [i18n("Add an app…")].concat(apps.map(a => a.name))
                    implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                    onActivated: index => {
                        if (index > 0)
                            kcm.setAppDelay(apps[index - 1].id, "5"); // Plasma's default delay
                        currentIndex = 0;
                    }
                }
            }
        }
    }
}
