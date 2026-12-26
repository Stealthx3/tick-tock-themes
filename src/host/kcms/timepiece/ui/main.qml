// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Workspace → Timepiece. The Timepiece pie's Move, Clock
// face and Always show set the same keys (rule 4.15); they stay as quick
// controls (maintainer, 2026-12-02).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Timepiece")

    readonly property var timepiece: kcm.settings("timepiecesettings.kcfg")
    readonly property bool installed: kcm.has("timepiecesettings.kcfg", "Placement")

    // The schema stores these as strings; the names mirror tick-tock-timepiece
    // (src/core/placement.cpp: rule 4.8's ten placements; src/core/tray.cpp:
    // rule 4.3's faces; Timepiece.qml's status glyphs, rule 4.12).
    readonly property var placements: [
        { id: "bottom-center", label: i18n("Bottom, centered") },
        { id: "bottom-left", label: i18n("Bottom, left") },
        { id: "bottom-right", label: i18n("Bottom, right") },
        { id: "top-center", label: i18n("Top, centered") },
        { id: "top-left", label: i18n("Top, left") },
        { id: "top-right", label: i18n("Top, right") },
        { id: "left-top", label: i18n("Left edge, top") },
        { id: "left-bottom", label: i18n("Left edge, bottom") },
        { id: "right-top", label: i18n("Right edge, top") },
        { id: "right-bottom", label: i18n("Right edge, bottom") }
    ]
    readonly property var faces: [
        { id: "minimal", label: i18n("Minimal") },
        { id: "classic", label: i18n("Classic") },
        { id: "detailed", label: i18n("Detailed") },
        { id: "digital", label: i18n("Digital") },
        { id: "wide-digital", label: i18n("Wide digital") }
    ]
    readonly property var glyphs: [
        { id: "volume", label: i18n("Volume") },
        { id: "microphone", label: i18n("Microphone") },
        { id: "network", label: i18n("Network") },
        { id: "bluetooth", label: i18n("Bluetooth") },
        { id: "vpn", label: i18n("VPN") },
        { id: "battery", label: i18n("Battery") }
    ]

    readonly property var sizes: [
        { id: "theme", label: i18n("The theme's size") },
        { id: "small", label: i18n("Small") },
        { id: "large", label: i18n("Large") },
        { id: "larger", label: i18n("Larger") }
    ]
    /// The status glyphs in the order set: listed ones first, the rest as usual.
    readonly property var orderedGlyphs: {
        if (!kcm.has("timepiecesettings.kcfg", "IconOrder"))
            return [];
        const listed = root.timepiece.IconOrder.map(id => root.glyphs.find(g => g.id === id)).filter(g => g !== undefined);
        return listed.concat(root.glyphs.filter(g => listed.indexOf(g) < 0));
    }
    /// Moves one glyph; tray apps' keys in the list keep their places.
    function moveGlyph(from, to) {
        const ids = root.orderedGlyphs.map(g => g.id);
        ids.splice(to, 0, ids.splice(from, 1)[0]);
        let next = 0;
        const order = root.timepiece.IconOrder.map(id => ids.indexOf(id) >= 0 ? ids[next++] : id);
        root.timepiece.IconOrder = order.concat(ids.slice(next));
    }

    Component.onCompleted: {
        if (kcm.openTrayApps)
            kcm.push("TrayApps.qml");
    }

    function indexOf(list, id) {
        return Math.max(0, list.findIndex(e => e.id === id));
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: !root.installed
            type: Kirigami.MessageType.Information
            text: i18n("The Timepiece is not installed, so its settings are not shown.")
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true
            visible: root.installed

            QQC2.ComboBox {
                Accessible.name: i18n("Placement")
                Kirigami.FormData.label: i18n("Placement:")
                model: root.placements.map(p => p.label)
                implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                currentIndex: root.installed ? root.indexOf(root.placements, root.timepiece.Placement) : 0
                onActivated: index => root.timepiece.Placement = root.placements[index].id
            }
            QQC2.Label {
                text: i18n("You can also drag the Timepiece, or use Move in its Timepiece pie.")
                opacity: 0.7
            }
            QQC2.RadioButton {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Drag it with:")
                text: i18nc("a modifier key", "Meta")
                checked: root.installed && root.timepiece.MoveModifier !== "alt"
                onToggled: if (checked) root.timepiece.MoveModifier = "meta"
            }
            QQC2.RadioButton {
                Accessible.name: text
                text: i18nc("a modifier key", "Alt")
                checked: root.installed && root.timepiece.MoveModifier === "alt"
                onToggled: if (checked) root.timepiece.MoveModifier = "alt"
            }

            QQC2.ComboBox {
                Accessible.name: i18n("Clock face")
                Kirigami.FormData.label: i18n("Clock face:")
                model: root.faces.map(f => f.label)
                currentIndex: root.installed ? root.indexOf(root.faces, root.timepiece.Face) : 0
                onActivated: index => root.timepiece.Face = root.faces[index].id
            }

            QQC2.ComboBox {
                Accessible.name: i18n("Size")
                Kirigami.FormData.label: i18n("Size:")
                visible: root.installed && kcm.has("timepiecesettings.kcfg", "Size")
                model: root.sizes.map(s => s.label)
                implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                currentIndex: visible ? root.indexOf(root.sizes, root.timepiece.Size) : 0
                onActivated: index => root.timepiece.Size = root.sizes[index].id
            }

            // One form row holding the whole list (audit TH-26): a Repeater
            // straight in the FormLayout re-created its rows on every move,
            // which broke Kirigami's layout and logged TypeErrors.
            ColumnLayout {
                Kirigami.FormData.label: i18n("Icon order:")
                spacing: 0
                Repeater {
                    model: root.orderedGlyphs
                    delegate: RowLayout {
                        id: orderRow
                        required property var modelData
                        required property int index
                        QQC2.Label {
                            text: orderRow.modelData.label
                            Layout.minimumWidth: Kirigami.Units.gridUnit * 6
                        }
                        QQC2.ToolButton {
                            Accessible.name: text
                            icon.name: "go-up"
                            display: QQC2.AbstractButton.IconOnly
                            // As the Pies editor's row buttons: the default
                            // padding left the icon no room, so it drew blank.
                            padding: Kirigami.Units.smallSpacing / 2
                            text: i18n("Move %1 earlier", orderRow.modelData.label)
                            QQC2.ToolTip.text: text
                            QQC2.ToolTip.visible: hovered
                            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                            enabled: orderRow.index > 0
                            onClicked: root.moveGlyph(orderRow.index, orderRow.index - 1)
                        }
                        QQC2.ToolButton {
                            Accessible.name: text
                            icon.name: "go-down"
                            display: QQC2.AbstractButton.IconOnly
                            padding: Kirigami.Units.smallSpacing / 2
                            text: i18n("Move %1 later", orderRow.modelData.label)
                            QQC2.ToolTip.text: text
                            QQC2.ToolTip.visible: hovered
                            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                            enabled: orderRow.index < root.orderedGlyphs.length - 1
                            onClicked: root.moveGlyph(orderRow.index, orderRow.index + 1)
                        }
                    }
                }
            }

            Repeater {
                model: root.glyphs
                delegate: QQC2.CheckBox {
                    Accessible.name: text
                    required property var modelData
                    required property int index
                    Kirigami.FormData.label: index === 0 ? i18n("Always show:") : ""
                    text: modelData.label
                    checked: root.installed && root.timepiece.AlwaysShow.indexOf(modelData.id) >= 0
                    // Other entries (tray apps' keys) are kept as they are.
                    onToggled: {
                        const now = root.timepiece.AlwaysShow.filter(id => id !== modelData.id);
                        root.timepiece.AlwaysShow = checked ? now.concat([modelData.id]) : now;
                    }
                }
            }
            QQC2.Label {
                text: i18n("Other icons show only when they are off, in use or need attention.")
                opacity: 0.7
                wrapMode: Text.Wrap
                Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            }
            // Each tray app's settings (plate p. 98), the Tray settings window
            // until 2026-12-25 (answer 8). Configure… in the Timepiece pie opens
            // this page at it (the module's argument "tray-apps").
            QQC2.Button {
                Accessible.name: i18n("Choose when each tray app shows, in Tray Apps")
                Kirigami.FormData.label: i18n("Tray apps:")
                text: i18n("Tray Apps…")
                icon.name: "configure"
                onClicked: kcm.push("TrayApps.qml")
            }
        }
    }
}
