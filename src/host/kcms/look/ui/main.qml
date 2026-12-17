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

    /// The speed steps offered, by their stored names (maintainer,
    /// 2026-12-16). The number is the speed: 2× takes half the time. `words`
    /// says it to a screen reader. A stored "slow" is no longer offered; it
    /// runs, and is shown, as 0.5×.
    readonly property var speedSteps: [
        { name: "off", text: i18nc("@item:inlistbox animation speed", "Disabled"), words: "" },
        { name: "slower", text: root.times(0.5), words: i18nc("@info animation speed, read by a screen reader", "half speed") },
        { name: "standard", text: root.times(1), words: i18nc("@info animation speed, read by a screen reader", "normal speed") },
        { name: "fast", text: root.times(1.5), words: i18nc("@info animation speed, read by a screen reader", "one and a half times the speed") },
        { name: "faster", text: root.times(2), words: i18nc("@info animation speed, read by a screen reader", "double speed") }
    ]
    readonly property var sameAsAll: ({ name: "", text: i18n("Same as all effects"), words: "" })

    /// A speed as a number in the person's own format: "1.5×", "1,5×".
    function times(n) {
        return i18nc("@item:inlistbox animation speed; %1 is a number such as 1.5", "%1×", Number(n).toLocaleString(Qt.locale(), "f", n % 1 === 0 ? 0 : 1));
    }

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

    // The stored name of a speed, as the step that shows it; "" is the same
    // as all effects. Owners store it as a string ("" follows all effects) or
    // as an Enum, whose choice "all" does.
    function speedOf(schema, entry) {
        const v = kcm.settings(schema)[entry];
        const choices = kcm.choices(schema, entry);
        const name = String(choices.length > 0 ? choices[v] : v).trim().toLowerCase();
        if (name === "slow")
            return "slower";
        return root.speedSteps.some(s => s.name === name) ? name : "";
    }
    function setSpeed(schema, entry, name) {
        const choices = kcm.choices(schema, entry);
        kcm.settings(schema)[entry] = choices.length > 0 ? choices.indexOf(name === "" ? "all" : name) : name;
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

            // ---- Animation speed ----
            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Animation speed")
            }
            SpeedBox {
                objectName: "AllEffects"
                Accessible.name: i18n("All effects")
                Kirigami.FormData.label: i18n("All effects:")
                model: root.speedSteps
                speed: root.speedOf("ticktock-themes.kcfg", "AllEffects")
                onPicked: name => root.setSpeed("ticktock-themes.kcfg", "AllEffects", name)
            }
            Repeater {
                model: root.effects.filter(e => kcm.has(e.schema, e.entry))
                delegate: SpeedBox {
                    required property var modelData
                    objectName: modelData.entry
                    Accessible.name: modelData.label
                    Kirigami.FormData.label: modelData.label + ":"
                    model: [root.sameAsAll].concat(root.speedSteps)
                    speed: root.speedOf(modelData.schema, modelData.entry)
                    onPicked: name => root.setSpeed(modelData.schema, modelData.entry, name)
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

    // A choice of speed steps ({ name, text, words }), showing `speed`.
    component SpeedBox: QQC2.ComboBox {
        id: box
        property string speed
        signal picked(string name)
        textRole: "text"
        implicitContentWidthPolicy: QQC2.ComboBox.WidestText
        currentIndex: Math.max(0, model.findIndex(s => s.name === speed))
        Accessible.description: model[currentIndex]?.words ?? ""
        onActivated: index => box.picked(model[index].name)
        delegate: QQC2.ItemDelegate {
            required property var modelData
            required property int index
            width: ListView.view ? ListView.view.width : implicitWidth
            text: modelData.text
            highlighted: box.highlightedIndex === index
            Accessible.name: modelData.words === "" ? modelData.text : modelData.text + ", " + modelData.words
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
