// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Notifications (shell settings list,
// "Notification hide delay", "Do not disturb"; rules 6.2, 6.3, 6.8).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root

    readonly property var notifications: kcm.settings("notificationssettings.kcfg")
    readonly property bool installed: kcm.has("notificationssettings.kcfg", "HideDelay")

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

            QQC2.ComboBox {
                Kirigami.FormData.label: i18n("Hide after:")
                model: root.delays.map(d => d.label)
                implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                currentIndex: root.installed ? Math.max(0, root.delays.findIndex(d => d.id === String(root.notifications.HideDelay))) : 0
                onActivated: index => root.notifications.HideDelay = root.delays[index].id
            }
            QQC2.Label {
                text: i18n("Aiming at a notification, or an open pie, pauses the countdown. Calls stay until answered.")
                opacity: 0.7
                wrapMode: Text.Wrap
                Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            }
            QQC2.Switch {
                Kirigami.FormData.label: i18n("Do not disturb:")
                text: checked ? i18n("On: new notifications go straight to recall") : i18n("Off")
                checked: root.installed && root.notifications.DoNotDisturb
                onToggled: root.notifications.DoNotDisturb = checked
            }
        }
    }
}
