// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Pies. Every value is written through its
// owner's installed schema (kcm.settings(<schema>), docs/settings-map.md).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Pies")

    readonly property var menus: kcm.settings("contextmenusettings.kcfg")
    readonly property bool hasMenus: kcm.has("contextmenusettings.kcfg", "Style")

    readonly property var componentNames: ({
        "contextmenusettings.kcfg": i18n("context pies"),
        "ticktock-pie.kcfg": i18n("the pie engine"),
        "ticktock-input.kcfg": i18n("input"),
        "homesettings.kcfg": i18n("the home pie")
    })

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: kcm.missingSchemas.length > 0
            type: Kirigami.MessageType.Information
            text: i18n("Some Tick-Tock components are not installed, so their settings are not shown: %1",
                        kcm.missingSchemas.map(s => root.componentNames[s] ?? s).join(", "))
        }

        // ---- Every static pie (maintainer, 2026-12-04) ----
        PieEditorView {
            Layout.fillWidth: true
            editor: kcm.editor
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            // ---- Context menus (rules 2.41 to 2.43) ----
            Kirigami.Separator {
                visible: root.hasMenus
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Context menus")
            }
            QQC2.RadioButton {
                Accessible.name: text
                visible: root.hasMenus
                Kirigami.FormData.label: i18n("Menus open as:")
                text: i18n("Pies (Shift with a right-click shows the list once)")
                checked: root.hasMenus && root.menus.Style === 0
                onToggled: if (checked) root.menus.Style = 0
            }
            QQC2.RadioButton {
                Accessible.name: text
                visible: root.hasMenus
                text: i18n("The classic list, in every app (suits screen readers)")
                checked: root.hasMenus && root.menus.Style === 1
                onToggled: if (checked) root.menus.Style = 1
            }
            ColumnLayout {
                visible: root.hasMenus && root.menus.Style === 0
                Kirigami.FormData.label: i18n("Classic list in:")
                Repeater {
                    model: root.hasMenus ? root.menus.ListApps : []
                    delegate: RowLayout {
                        required property string modelData
                        readonly property var app: kcm.application(modelData)
                        Kirigami.Icon {
                            Accessible.ignored: true
                            source: app.icon ?? "application-x-executable"
                            Layout.preferredWidth: Kirigami.Units.iconSizes.small
                            Layout.preferredHeight: Kirigami.Units.iconSizes.small
                        }
                        QQC2.Label { text: app.name ?? modelData }
                        QQC2.ToolButton {
                            Accessible.name: text
                            icon.name: "list-remove"
                            display: QQC2.AbstractButton.IconOnly
                            text: i18n("Use pies in %1", app.name ?? modelData)
                            QQC2.ToolTip.text: text
                            QQC2.ToolTip.visible: hovered
                            onClicked: root.menus.ListApps = root.menus.ListApps.filter(id => id !== modelData)
                        }
                    }
                }
                QQC2.Label {
                    visible: root.hasMenus && root.menus.ListApps.length === 0
                    text: i18n("No app: every menu opens as a pie.")
                    opacity: 0.7
                }
                QQC2.ComboBox {
                    id: addApp
                    Accessible.name: i18n("Add an app to the classic list")
                    readonly property var apps: root.hasMenus ? kcm.applications().filter(a => root.menus.ListApps.indexOf(a.id) < 0) : []
                    model: [i18n("Add an app…")].concat(apps.map(a => a.name))
                    implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                    onActivated: index => {
                        if (index > 0)
                            root.menus.ListApps = root.menus.ListApps.concat([apps[index - 1].id]);
                        currentIndex = 0;
                    }
                }
            }

            // ---- Context pies' slot memory (tick-tock-context-pies F-09) ----
            // [ContextMenus] ForgetSlices: never (default), after a number
            // of openings or after a number of days; each number is used only
            // by its own mode.
            ColumnLayout {
                id: forget
                visible: kcm.has("contextmenusettings.kcfg", "ForgetSlices")
                Kirigami.FormData.label: i18n("Forget a context pie's slot positions:")
                spacing: 0
                readonly property int mode: visible ? root.menus.ForgetSlices : 0
                QQC2.RadioButton {
                    Accessible.name: i18n("Never forget a context pie's slot positions")
                    text: i18n("Never")
                    checked: forget.mode === 0
                    onToggled: if (checked) root.menus.ForgetSlices = 0
                }
                RowLayout {
                    QQC2.RadioButton {
                        Accessible.name: i18n("Forget slot positions after a number of openings")
                        text: i18n("After")
                        checked: forget.mode === 1
                        onToggled: if (checked) root.menus.ForgetSlices = 1
                    }
                    QQC2.SpinBox {
                        Accessible.name: i18n("Openings before slot positions are forgotten")
                        enabled: forget.mode === 1
                        from: 1
                        to: 1000
                        value: forget.visible ? root.menus.ForgetAfterOpenings : 20
                        onValueModified: root.menus.ForgetAfterOpenings = value
                    }
                    QQC2.Label { text: i18n("openings") }
                }
                RowLayout {
                    QQC2.RadioButton {
                        Accessible.name: i18n("Forget slot positions after a number of days")
                        text: i18n("After")
                        checked: forget.mode === 2
                        onToggled: if (checked) root.menus.ForgetSlices = 2
                    }
                    QQC2.SpinBox {
                        Accessible.name: i18n("Days before slot positions are forgotten")
                        enabled: forget.mode === 2
                        from: 1
                        to: 3650
                        value: forget.visible ? root.menus.ForgetAfterDays : 30
                        onValueModified: root.menus.ForgetAfterDays = value
                    }
                    QQC2.Label { text: i18n("days") }
                }
            }

            // ---- Typing in a pie (rule 2.44) ----
            QQC2.CheckBox {
                Accessible.name: text
                visible: kcm.has("homesettings.kcfg", "TypeToSearch")
                Kirigami.FormData.label: i18n("Typing in a pie:")
                text: i18n("Starts a search")
                checked: visible && kcm.settings("homesettings.kcfg").TypeToSearch
                onToggled: kcm.settings("homesettings.kcfg").TypeToSearch = checked
            }

            // ---- Pie sizes (rule 1.15) ----
            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Pie sizes")
            }
            QQC2.Label {
                Kirigami.FormData.label: i18n("Remembered sizes:")
                text: kcm.forgetZooms ? i18n("Forgotten when you apply")
                    : kcm.rememberedZooms === 0 ? i18n("None: every pie opens at its theme size")
                    : i18np("%1 pie opens at the size you last gave it", "%1 pies open at the size you last gave them", kcm.rememberedZooms)
            }
            QQC2.Button {
                Accessible.name: text
                text: i18n("Forget remembered sizes")
                icon.name: "edit-clear-history"
                enabled: kcm.rememberedZooms > 0 && !kcm.forgetZooms
                onClicked: kcm.forgetZooms = true
            }
            QQC2.Label {
                text: i18n("Grow or shrink an open pie, the Timepiece's clock or a list with the inputs below.")
                opacity: 0.7
            }
            // Which inputs zoom ([Input]; controller triggers are release 2).
            Repeater {
                model: [
                    { entry: "ZoomWheel", label: i18n("Ctrl and the scroll wheel") },
                    { entry: "ZoomPinch", label: i18n("A pinch (touchpad or touch screen)") },
                    { entry: "ZoomKeys", label: i18n("Ctrl with plus and minus") }
                ].filter(e => kcm.has("ticktock-input.kcfg", e.entry))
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

        }
    }
}
