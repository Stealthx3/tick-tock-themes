// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Appearance & Style → Pie Animations, beside Plasma's
// Animations. Each effect's own speed is written through its owner's
// installed schema (kcm.settings(<schema>), docs/settings-map.md); the global
// speed is Plasma's (kdeglobals AnimationDurationFactor, maintainer,
// 2026-12-25), set on Plasma's Animations page.

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root
    Accessible.role: Accessible.Pane
    Accessible.name: i18n("Pie Animations")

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
    /// An effect with no speed of its own follows Plasma's global animation
    /// speed (Animations; maintainer, 2026-12-25).
    readonly property var sameAsAll: ({ name: "", text: i18n("Same as Plasma's speed"), words: "" })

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

            // Every effect follows Plasma's global animation speed, which also
            // sets KWin's own animations (window tiling, the desktop switch).
            QQC2.Button {
                Accessible.name: i18n("Change the global animation speed, in Animations")
                Kirigami.FormData.label: i18n("Global speed:")
                text: i18n("Animations…")
                icon.name: "preferences-desktop-effects"
                onClicked: KCM.KCMLauncher.openSystemSettings("kcm_animations")
            }
            QQC2.Label {
                text: i18n("Every effect below follows it unless you give it a speed of its own. It also sets window tiling and the desktop switch.")
                opacity: 0.7
                wrapMode: Text.Wrap
                Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            }
            Kirigami.Separator {
                Kirigami.FormData.isSection: true
                Kirigami.FormData.label: i18n("Each effect")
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
}
