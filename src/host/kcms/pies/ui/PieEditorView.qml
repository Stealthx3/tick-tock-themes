// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Pick a static pie, see it in the real look, and Move, Replace, Remove and
// Add its slices (docs/pie-layouts.md). The list beside the preview does
// every edit, so it works by keyboard and screen reader.

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    id: view
    Accessible.role: Accessible.Grouping
    Accessible.name: i18n("Pie editor")

    required property var editor

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: view.editor.pies.length === 0
        type: Kirigami.MessageType.Information
        text: i18n("No installed component offers a pie to edit yet.")
    }
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: view.editor.error !== ""
        type: Kirigami.MessageType.Warning
        text: view.editor.error
    }

    RowLayout {
        visible: view.editor.pies.length > 0
        QQC2.Label { text: i18n("Pie:") }
        QQC2.ComboBox {
            Accessible.name: i18n("Pie to edit")
            model: view.editor.pies.map(p => p.name)
            implicitContentWidthPolicy: QQC2.ComboBox.WidestText
            currentIndex: view.editor.pies.findIndex(p => p.id === view.editor.current)
            onActivated: index => view.editor.current = view.editor.pies[index].id
        }
        QQC2.Button {
            Accessible.name: text
            text: i18n("Undo")
            icon.name: "edit-undo"
            enabled: view.editor.canUndo
            onClicked: view.editor.undo()
        }
        QQC2.Button {
            Accessible.name: text
            text: i18n("Reset")
            QQC2.ToolTip.text: i18n("Restore this tab's default")
            QQC2.ToolTip.visible: hovered
            enabled: !view.editor.isDefault
            onClicked: view.editor.restoreDefault()
        }
    }

    // Each form has its own layout (docs/pie-layouts.md, "Forms").
    QQC2.TabBar {
        objectName: "formTabs"
        visible: view.editor.pies.length > 0
        Layout.fillWidth: true
        currentIndex: view.editor.form
        onCurrentIndexChanged: view.editor.form = currentIndex
        QQC2.TabButton { Accessible.name: text; text: i18n("Full pie") }
        QQC2.TabButton { Accessible.name: text; text: i18n("Fan") }
        QQC2.TabButton { Accessible.name: text; text: i18n("Half-fan") }
    }

    RowLayout {
        Layout.fillWidth: true
        visible: view.editor.pies.length > 0
        spacing: Kirigami.Units.largeSpacing

        // The preview: the real engine and look, taking no input.
        Loader {
            id: preview
            Layout.preferredWidth: Kirigami.Units.gridUnit * 20
            Layout.preferredHeight: Kirigami.Units.gridUnit * 20
            Layout.alignment: Qt.AlignTop
            source: "PiePreview.qml"
            Accessible.role: Accessible.Graphic
            Accessible.name: i18n("Preview of the %1 pie, %2", (view.editor.pies.find(p => p.id === view.editor.current)?.name ?? ""), [i18n("full pie"), i18n("fan"), i18n("half-fan")][view.editor.form] ?? "")
            Accessible.description: i18n("Shows the slices in the order listed on the right, dimmed where the live pie dimmed them when last shown. It takes no input.")
            onLoaded: {
                item.fan = Qt.binding(() => view.editor.fan);
                item.menu = Qt.binding(() => view.editor.menu);
                item.pieId = Qt.binding(() => view.editor.current);
                item.liveIds = Qt.binding(() => view.editor.liveIds);
            }
            QQC2.Label {
                anchors.centerIn: parent
                visible: parent.status === Loader.Error
                text: i18n("The preview needs the Tick-Tock pie engine.")
            }
        }

        // The slice list takes what the preview leaves and may shrink to
        // nothing: the name elides first, the buttons are never clipped.
        ColumnLayout {
            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            Repeater {
                model: view.editor.slices
                delegate: RowLayout {
                    id: row
                    Layout.fillWidth: true
                    spacing: 0
                    required property var modelData
                    required property int index
                    readonly property int count: view.editor.slices.length
                    /// The last slice with an item: a pie keeps at least one
                    /// (audit TH-32: removing every slice saved an empty pie).
                    readonly property bool lastItem: !modelData.empty && view.editor.slices.filter(s => !s.empty).length <= 1
                    readonly property string name: modelData.empty ? i18n("Empty") : modelData.label
                    /// Why the live pie dimmed this slice when last shown
                    /// (undefined: it did not). The preview shows it; this reads it.
                    readonly property var dimmed: preview.item?.dims?.[view.editor.liveIds[index] || "-"]

                    objectName: "sliceRow-" + index
                    Accessible.role: Accessible.ListItem
                    Accessible.name: i18n("Slice %1: %2", row.index + 1, row.name)
                    Accessible.description: dimmed === undefined ? "" : dimmed ? i18n("Dimmed in the live pie: %1", dimmed) : i18n("Dimmed in the live pie")
                    Kirigami.Icon {
                        Accessible.ignored: true // decorative: the row's label names it
                        objectName: "sliceIcon"
                        source: row.modelData.icon
                        // Ember's glyphs are black files in hicolor: the text color here.
                        isMask: String(row.modelData.icon).startsWith("tt-")
                        Layout.preferredWidth: Kirigami.Units.iconSizes.small
                        Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    }
                    QQC2.Label {
                        text: i18n("%1. %2", row.index + 1, row.name)
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.leftMargin: Kirigami.Units.smallSpacing
                    }
                    SliceButton {
                        Accessible.name: text
                        icon.name: "go-up"
                        text: i18n("Move %1 one place back", row.name)
                        onClicked: view.editor.move(row.index, (row.index + row.count - 1) % row.count)
                    }
                    SliceButton {
                        Accessible.name: text
                        icon.name: "go-down"
                        text: i18n("Move %1 one place on", row.name)
                        onClicked: view.editor.move(row.index, (row.index + 1) % row.count)
                    }
                    SliceButton {
                        Accessible.name: text
                        icon.name: row.modelData.empty ? "list-add" : "document-replace"
                        text: row.modelData.empty ? i18n("Add a slice here") : i18n("Replace %1", row.name)
                        enabled: !row.modelData.fixed
                        onClicked: picker.openFor(row.index, row.modelData.empty)
                    }
                    SliceButton {
                        Accessible.name: text
                        objectName: "changeIcon"
                        icon.name: "preferences-desktop-icons"
                        text: i18n("Change icon of %1…", row.name)
                        enabled: !row.modelData.empty
                        onClicked: iconPicker.item.openFor(row.index)
                    }
                    SliceButton {
                        Accessible.name: text
                        icon.name: "edit-reset"
                        text: i18n("Reset icon of %1", row.name)
                        enabled: !row.modelData.empty && !row.modelData.ownIcon
                        onClicked: view.editor.setIcon(row.index, "")
                    }
                    SliceButton {
                        Accessible.name: text
                        icon.name: "list-remove"
                        text: row.lastItem ? i18n("A pie keeps at least one slice") : i18n("Remove %1", row.name)
                        enabled: !row.modelData.empty && !row.modelData.fixed && !row.lastItem
                        onClicked: view.editor.remove(row.index)
                    }
                }
            }
            QQC2.Button {
                Accessible.name: text
                text: i18n("Add a slice")
                icon.name: "list-add"
                enabled: view.editor.canAppend
                onClicked: picker.openFor(view.editor.slices.length, true)
            }
        }
    }

    Kirigami.PromptDialog {
        id: picker

        property int at: 0
        property bool adding: false

        function openFor(index, add) {
            at = index;
            adding = add;
            choice.currentIndex = 0;
            open();
        }

        title: adding ? i18n("Add a slice") : i18n("Replace the slice")
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: {
            const c = view.editor.choices[choice.currentIndex];
            if (!c)
                return;
            if (adding)
                view.editor.add(at, c.entry);
            else
                view.editor.replace(at, c.entry);
        }

        ColumnLayout {
            QQC2.ComboBox {
                id: choice
                Accessible.name: i18n("Slice to put here")
                Layout.fillWidth: true
                model: view.editor.choices.map(c => c.label)
            }
            QQC2.Button {
                Accessible.name: text
                visible: view.editor.acceptsFolders
                text: i18n("Choose a folder…")
                icon.name: "folder"
                onClicked: {
                    picker.close();
                    folders.open();
                }
            }
        }
    }

    // KDE's icon picker (theme icons and image files). Loaded apart, so the
    // page works without its module.
    Loader {
        id: iconPicker
        source: "IconPicker.qml"
        onLoaded: item.picked.connect((at, icon) => view.editor.setIcon(at, icon))
    }

    FolderDialog {
        id: folders
        onAccepted: view.editor.addFolder(picker.at, selectedFolder, !picker.adding)
    }

    component SliceButton: QQC2.ToolButton {
        display: QQC2.AbstractButton.IconOnly
        padding: Kirigami.Units.smallSpacing / 2
        // A full-color icon (the red Remove) does not grey out by itself
        // (audit TH-33): a disabled button is drawn faint.
        opacity: enabled ? 1 : 0.35
        Layout.alignment: Qt.AlignRight
        QQC2.ToolTip.text: text
        QQC2.ToolTip.visible: hovered
    }
}
