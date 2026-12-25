// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Colors & Themes → Tick-Tock Sounds. Every value is written
// through themes' installed schema, its [Sound] group only
// (kcm.settings(<schema>), docs/settings-map.md).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Tick-Tock Sounds")

    readonly property var themes: kcm.settings("ticktock-themes.kcfg")

    /// The feedback events with a level of their own (the theme format's).
    readonly property var levels: [
        { entry: "OpenLevel", label: i18n("Opening a pie") },
        { entry: "TickLevel", label: i18n("Aim and step ticks") },
        { entry: "SelectLevel", label: i18n("Selecting") },
        { entry: "BackLevel", label: i18n("Going back") },
        { entry: "CancelLevel", label: i18n("Cancelling") },
        { entry: "SubmenuLevel", label: i18n("Opening a submenu") },
        { entry: "DetentLevel", label: i18n("Dial steps") },
        { entry: "NotchLevel", label: i18n("Detent stops") },
        { entry: "FlipLevel", label: i18n("Turning a switch on") },
        { entry: "FlipOffLevel", label: i18n("Turning a switch off") },
        { entry: "NotificationArriveLevel", label: i18n("A notification arriving") },
        { entry: "NotificationFoldLevel", label: i18n("A notification folding away") },
        { entry: "TimepieceDodgeLevel", label: i18n("The Timepiece moving aside") },
        { entry: "TimepieceWakeLevel", label: i18n("The Timepiece waking") }
    ]

    /// The theme format's event for a level entry: "OpenLevel" is "open".
    function eventOf(entry) {
        const name = entry.slice(0, -"Level".length);
        return name.charAt(0).toLowerCase() + name.slice(1);
    }
    /// What a sound plays at with the page's values, not yet applied: All
    /// sounds x its category's volume x its own level.
    function previewVolume(event, entry) {
        const t = root.themes;
        const category = ["detent", "notch", "flip", "flipOff"].indexOf(event) >= 0 ? "ControlsVolume"
                       : event.startsWith("notification") ? "NotificationsVolume"
                       : event.startsWith("timepiece") ? "TimepieceVolume" : "PiesVolume";
        return (t.AllSounds ?? 1) * (t[category] ?? 1) * (t.FeedbackVolume ?? 1) * (t[entry] ?? 1);
    }

    /// A volume per kind of sound under the All sounds master (maintainer,
    /// 2026-12-08); the ambiance is the last.
    readonly property var categories: [
        { entry: "PiesVolume", label: i18n("Pies") },
        { entry: "ControlsVolume", label: i18n("Controls") },
        { entry: "NotificationsVolume", label: i18n("Notifications") },
        { entry: "TimepieceVolume", label: i18n("The Timepiece") },
        { entry: "AmbianceVolume", label: i18n("Ambiance on the Table") }
    ]

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: kcm.missingSchemas.length > 0
            type: Kirigami.MessageType.Information
            text: i18n("Tick-Tock's themes are not installed, so their sound settings are not shown.")
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true
            visible: kcm.missingSchemas.length === 0

            // ---- Sound ----
            QQC2.Switch {
                id: themeSounds
                // Named for what it switches, not its state (audit TH-15).
                Accessible.name: i18n("Theme sounds")
                Kirigami.FormData.label: i18n("Theme sounds:")
                text: checked ? i18n("On") : i18n("Off")
                checked: root.themes.ThemeSounds === 0
                onToggled: root.themes.ThemeSounds = checked ? 0 : 1
            }
            QQC2.Button {
                Accessible.name: text
                Kirigami.FormData.label: i18n("System sounds:")
                text: i18n("Choose in System Sounds…")
                icon.name: "preferences-desktop-sound"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_soundtheme")
            }
            LevelSlider {
                // Off with Theme sounds off, kept visible (audit TH-18).
                enabled: themeSounds.checked
                Accessible.name: i18n("All sounds")
                Kirigami.FormData.label: i18n("All sounds:")
                label: i18n("All sounds")
                settings: root.themes
                entry: "AllSounds"
            }
            // One row holding the category volumes (a Repeater straight in the
            // FormLayout breaks it, audit TH-26).
            ColumnLayout {
                id: categoryVolumes
                Kirigami.FormData.label: i18n("Volume of:")
                spacing: 0
                // The names share one column as wide as the widest, so the
                // sliders line up whatever the font (Ember's Inter at 11.5 pt
                // pushed "Ambiance on the Table" past a fixed width).
                readonly property real nameWidth: Math.max(Kirigami.Units.gridUnit * 8,
                    ...root.categories.map(category => Math.ceil(categoryNames.advanceWidth(category.label)))) + Kirigami.Units.smallSpacing
                FontMetrics {
                    id: categoryNames
                    font: Kirigami.Theme.defaultFont
                }
                Repeater {
                    model: root.categories
                    delegate: RowLayout {
                        id: categoryRow
                        required property var modelData
                        QQC2.Label {
                            text: categoryRow.modelData.label
                            Layout.minimumWidth: categoryVolumes.nameWidth
                        }
                        LevelSlider {
                            enabled: themeSounds.checked
                            label: categoryRow.modelData.label
                            settings: root.themes
                            entry: categoryRow.modelData.entry
                        }
                    }
                }
            }
            QQC2.CheckBox {
                Accessible.name: text
                id: showLevels
                enabled: themeSounds.checked
                Kirigami.FormData.label: i18n("Each sound:")
                text: i18n("Show a level for each sound")
            }
            Repeater {
                model: showLevels.checked ? root.levels : []
                delegate: LevelSlider {
                    id: levelRow
                    required property var modelData
                    enabled: themeSounds.checked
                    // The slider's own name (audit TH-14: the form label is
                    // not on the slider, so all eleven were unnamed).
                    label: modelData.label
                    Kirigami.FormData.label: modelData.label + ":"
                    settings: root.themes
                    entry: modelData.entry
                    // A play button, at the level on the page (audit TH-16).
                    Loader {
                        source: "SoundPreview.qml"
                        onLoaded: {
                            const event = root.eventOf(levelRow.modelData.entry);
                            item.event = event;
                            item.label = Qt.binding(() => levelRow.modelData.label);
                            item.volume = Qt.binding(() => root.previewVolume(event, levelRow.modelData.entry));
                        }
                    }
                }
            }
        }
    }

    component LevelSlider: RowLayout {
        property var settings
        property string entry
        property string label
        QQC2.Slider {
            id: slider
            Accessible.name: parent.label
            from: 0
            to: 1
            stepSize: 0.05
            value: parent.settings[parent.entry]
            onMoved: parent.settings[parent.entry] = value
        }
        QQC2.Label {
            text: i18nc("a sound level", "%1%", Math.round(slider.value * 100))
        }
    }
}
