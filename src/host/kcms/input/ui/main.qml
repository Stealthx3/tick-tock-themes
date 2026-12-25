// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Input & Output → Pie input. Every value is written
// through its owner's installed schema (kcm.settings(<schema>),
// docs/settings-map.md).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Pie Input")

    readonly property var componentNames: ({
        "ticktock-input.kcfg": i18n("input"),
        "table.kcfg": i18n("the Table")
    })
    readonly property var zoomInputs: [
        { entry: "ZoomWheel", label: i18n("Ctrl and the scroll wheel") },
        { entry: "ZoomPinch", label: i18n("A pinch (touchpad or touch screen)") },
        { entry: "ZoomKeys", label: i18n("Ctrl with plus and minus") }
    ].filter(e => kcm.has("ticktock-input.kcfg", e.entry))
    readonly property var summons: [
        { entry: "OverlaySummonPieSlice", label: i18n("The Table pie's Widgets slice") },
        { entry: "OverlaySummonGesture", label: i18n("A four-finger pinch out") }
    ].filter(e => kcm.has("table.kcfg", e.entry))

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: kcm.missingSchemas.length > 0
            type: Kirigami.MessageType.Information
            text: i18n("Some Tick-Tock components are not installed, so their settings are not shown: %1",
                        kcm.missingSchemas.map(s => root.componentNames[s] ?? s).join(", "))
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            // ---- Pie sizes (rule 1.15; controller triggers are release 2) ----
            Kirigami.Separator {
                visible: root.zoomInputs.length > 0
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Pie sizes")
            }
            Repeater {
                model: root.zoomInputs
                delegate: QQC2.CheckBox {
                    Accessible.name: text
                    required property var modelData
                    required property int index
                    Kirigami.FormData.label: index === 0 ? i18n("Zoom pies, the clock and lists with:") : ""
                    text: modelData.label
                    checked: kcm.settings("ticktock-input.kcfg")[modelData.entry]
                    onToggled: kcm.settings("ticktock-input.kcfg")[modelData.entry] = checked
                }
            }

            // ---- The widget overlay (shell settings list, Input) ----
            Kirigami.Separator {
                visible: root.summons.length > 0
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Widgets over windows")
            }
            Repeater {
                model: root.summons
                delegate: QQC2.CheckBox {
                    Accessible.name: text
                    required property var modelData
                    required property int index
                    Kirigami.FormData.label: index === 0 ? i18n("Open widgets over windows with:") : ""
                    text: modelData.label
                    checked: kcm.settings("table.kcfg")[modelData.entry]
                    onToggled: kcm.settings("table.kcfg")[modelData.entry] = checked
                }
            }
            // The keyboard summon is Plasma's global shortcut (Meta+Space):
            // unbinding it there turns it off.
            QQC2.Button {
                Accessible.name: i18n("Change the widget overlay's keyboard shortcut, in Shortcuts")
                visible: root.summons.length > 0
                Kirigami.FormData.label: root.summons.length > 0 ? i18n("Keyboard shortcut:") : ""
                text: i18n("Shortcuts…")
                icon.name: "preferences-desktop-keyboard-shortcut"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_keys")
            }
        }
    }
}
