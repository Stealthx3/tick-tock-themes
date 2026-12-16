// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Look and Sound. Every value is written through
// its owner's installed schema (kcm.settings(<schema>), docs/settings-map.md).

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Look and Sound")

    readonly property var themes: kcm.settings("ticktock-themes.kcfg")

    /// Who owns each schema, for the note when one is not installed.
    readonly property var componentNames: ({
        "ticktock-pie.kcfg": i18n("the pie engine"),
        "controlssettings.kcfg": i18n("the controls"),
        "timepiecesettings.kcfg": i18n("the Timepiece"),
        "windowssettings.kcfg": i18n("windows"),
        "notificationssettings.kcfg": i18n("notifications"),
        "table.kcfg": i18n("the Table")
    })

    /// The speed steps (shell settings list, "Animation speed").
    readonly property var stepNames: ["off", "faster", "fast", "standard", "slow", "slower"]
    readonly property var stepLabels: [i18n("Off"), i18n("Faster"), i18n("Fast"), i18n("Standard"), i18n("Slow"), i18n("Slower")]

    /// Every effect with its own speed, by owner (shell settings list,
    /// "Animation speed"); a row shows when its owner's schema is installed.
    readonly property var effects: [
        { schema: "ticktock-pie.kcfg", entry: "OpeningSpeed", label: i18n("Pie opening") },
        { schema: "ticktock-pie.kcfg", entry: "ClosingSpeed", label: i18n("Pie closing") },
        { schema: "ticktock-pie.kcfg", entry: "AimHighlightSpeed", label: i18n("Aim highlight") },
        { schema: "ticktock-pie.kcfg", entry: "HubLabelSpeed", label: i18n("Hub label") },
        { schema: "ticktock-pie.kcfg", entry: "SwapSpeed", label: i18n("Home and context swap") },
        { schema: "ticktock-pie.kcfg", entry: "SubmenuSpeed", label: i18n("Child rings and node chains") },
        { schema: "ticktock-pie.kcfg", entry: "ZoomSpeed", label: i18n("Pie zoom") },
        { schema: "controlssettings.kcfg", entry: "ControlsSpeed", label: i18n("Controls") },
        { schema: "timepiecesettings.kcfg", entry: "TimepieceSpeed", label: i18n("The Timepiece") },
        { schema: "windowssettings.kcfg", entry: "OverviewSpeed", label: i18n("Window overview") },
        { schema: "windowssettings.kcfg", entry: "CardFlipSpeed", label: i18n("Alt+Tab card flip") },
        { schema: "notificationssettings.kcfg", entry: "NotificationSpeed", label: i18n("Notifications") },
        { schema: "notificationssettings.kcfg", entry: "RecallSpeed", label: i18n("Recall list") },
        { schema: "table.kcfg", entry: "WidgetOverlaySpeed", label: i18n("Widget overlay") },
        { schema: "table.kcfg", entry: "WallpaperChangeSpeed", label: i18n("Wallpaper change") }
    ]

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

    // A per-effect speed: "Same as all effects", then the six steps. Owners
    // store it as a string ("" is the same as all effects) or as an Enum whose
    // first choice is "all".
    function effectIndex(e) {
        const s = kcm.settings(e.schema);
        const v = s[e.entry];
        if (kcm.choices(e.schema, e.entry).length > 0)
            return v;
        const i = root.stepNames.indexOf(String(v).toLowerCase());
        return i < 0 ? 0 : i + 1;
    }
    function setEffect(e, index) {
        const s = kcm.settings(e.schema);
        if (kcm.choices(e.schema, e.entry).length > 0)
            s[e.entry] = index;
        else
            s[e.entry] = index === 0 ? "" : root.stepNames[index - 1];
    }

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

            // ---- Theme ----
            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Theme")
            }
            QQC2.Button {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Global theme:")
                text: i18n("Choose in Global Theme…")
                icon.name: "preferences-desktop-theme-global"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_lookandfeel")
            }
            QQC2.RadioButton {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Pies follow:")
                // The pack [Theme] Name names (empty is Ember): a shipped name,
                // an installed id or a folder (audit TH-20).
                readonly property string pack: {
                    const n = String(root.themes.Name ?? "").replace(/\/+$/, "");
                    const base = n.substring(n.lastIndexOf("/") + 1);
                    return base.length > 0 ? base.charAt(0).toUpperCase() + base.substring(1) : "Ember";
                }
                text: i18n("Tick-Tock's theme (%1)", pack)
                checked: root.themes.Source === 0
                onToggled: if (checked) root.themes.Source = 0
            }
            QQC2.RadioButton {
                Accessible.name: text
                text: i18n("The Plasma theme")
                checked: root.themes.Source === 1
                onToggled: if (checked) root.themes.Source = 1
            }
            // The app colors the Tick-Tock theme asks for (Ember: dark),
            // applied on Apply when it is picked, never at login.
            Loader {
                id: appColors
                Kirigami.FormData.label: i18n("Apps:")
                visible: status === Loader.Ready && item.visible
                source: "AppColorsBox.qml"
                onLoaded: {
                    item.settings = Qt.binding(() => root.themes);
                    item.module = kcm;
                }
            }
            // Apps drawn with the theme's own icons wherever Tick-Tock draws them.
            Loader {
                visible: status === Loader.Ready && item.visible
                source: "AppIconsBox.qml"
                onLoaded: item.settings = Qt.binding(() => root.themes)
            }

            // ---- Sound ----
            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Sound")
            }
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
                Kirigami.FormData.label: i18n("Volume of:")
                spacing: 0
                Repeater {
                    model: root.categories
                    delegate: RowLayout {
                        id: categoryRow
                        required property var modelData
                        QQC2.Label {
                            text: categoryRow.modelData.label
                            Layout.minimumWidth: Kirigami.Units.gridUnit * 8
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

            // ---- Animation speed ----
            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Animation speed")
            }
            QQC2.ComboBox {
                Accessible.name: i18n("All effects")
                Kirigami.FormData.label: i18n("All effects:")
                implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                model: root.stepLabels
                currentIndex: root.themes.AllEffects
                onActivated: index => root.themes.AllEffects = index
            }
            Repeater {
                model: root.effects.filter(e => kcm.has(e.schema, e.entry))
                delegate: QQC2.ComboBox {
                    required property var modelData
                    implicitContentWidthPolicy: QQC2.ComboBox.WidestText
                    Kirigami.FormData.label: modelData.label + ":"
                    model: [i18n("Same as all effects")].concat(root.stepLabels)
                    currentIndex: root.effectIndex(modelData)
                    onActivated: index => root.setEffect(modelData, index)
                }
            }
            // Tiling and the desktop switch are KWin's own animations, set by
            // Plasma's animation speed; Tick-Tock has no setting of its own.
            QQC2.Button {
                Accessible.name: text
                Kirigami.FormData.label: i18n("Window tiling and desktop switch:")
                text: i18n("Plasma's animation speed…")
                icon.name: "preferences-desktop-effects"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_animations")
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
