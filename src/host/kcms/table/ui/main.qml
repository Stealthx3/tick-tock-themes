// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → The Table (shell settings list, "Wallpaper
// scope"; rules 5.8, 5.9). Virtual desktops and screens are KDE's modules.

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("The Table")

    readonly property var table: kcm.settings("table.kcfg")
    readonly property bool installed: kcm.has("table.kcfg", "WallpaperPerDesktop")

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: !root.installed
            type: Kirigami.MessageType.Information
            text: i18n("The Table is not installed, so its settings are not shown.")
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true
            visible: root.installed

            // One Table card for every screen, or one each (tick-tock-table
            // C-01; the Table's key). Shown when the Table declares it.
            QQC2.Switch {
                Accessible.name: i18n("One shared Table card")
                Accessible.description: checked ? i18n("Every screen shows the same card") : i18n("Each screen has its own card")
                Kirigami.FormData.label: i18n("Table card:")
                visible: kcm.has("table.kcfg", "TableCardShared")
                text: i18n("One shared Table card")
                checked: visible && root.table.TableCardShared
                onToggled: root.table.TableCardShared = checked
            }
            QQC2.Label {
                visible: kcm.has("table.kcfg", "TableCardShared")
                text: i18n("Off: each screen has a card of its own.")
                opacity: 0.7
            }
            QQC2.CheckBox {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Wallpaper:")
                text: i18n("A wallpaper for each virtual desktop")
                checked: root.installed && root.table.WallpaperPerDesktop
                onToggled: root.table.WallpaperPerDesktop = checked
            }
            QQC2.Label {
                text: i18n("Each screen always has its own. Change the wallpaper from the Table pie's Wallpaper slice.")
                opacity: 0.7
                wrapMode: Text.Wrap
                Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            }
            // The widget overlay's summons (shell settings list, Input).
            Repeater {
                model: [
                    { entry: "OverlaySummonPieSlice", label: i18n("The Table pie's Widgets slice") },
                    { entry: "OverlaySummonKey", label: i18n("The keyboard shortcut") },
                    { entry: "OverlaySummonGesture", label: i18n("A four-finger pinch out") }
                ].filter(e => kcm.has("table.kcfg", e.entry))
                delegate: QQC2.CheckBox {
                    Accessible.name: text
                    required property var modelData
                    required property int index
                    Kirigami.FormData.label: index === 0 ? i18n("Open widgets over windows with:") : ""
                    text: modelData.label
                    checked: root.table[modelData.entry]
                    onToggled: root.table[modelData.entry] = checked
                }
            }
            QQC2.Button {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Desktops:")
                text: i18n("Virtual Desktops…")
                icon.name: "preferences-desktop-virtual"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_kwin_virtualdesktops")
            }
            QQC2.Button {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Screens:")
                text: i18n("Display Configuration…")
                icon.name: "preferences-desktop-display"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_kscreen")
            }
        }
    }
}
