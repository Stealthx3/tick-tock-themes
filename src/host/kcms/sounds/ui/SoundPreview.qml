// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Plays one sound of the active theme at the level set on the page, before
// Apply (audit TH-16: eleven levels and no way to hear them). Loaded by path,
// so a page without Tick-Tock's themes module shows no button.

import QtQuick
import QtQuick.Controls as QQC2
import org.ticktock.themes

QQC2.ToolButton {
    id: button
    /// The theme format's event ("open", "tick", ...) and the row's name.
    property string event
    property string label
    /// The unsaved product: All sounds x the category's volume x the level.
    property real volume: 1

    icon.name: "media-playback-start"
    display: QQC2.AbstractButton.IconOnly
    text: i18n("Play %1", label)
    Accessible.name: text
    QQC2.ToolTip.text: text
    QQC2.ToolTip.visible: hovered
    enabled: player.theme !== null && (player.theme.sounds[event] !== undefined || event === "tick")
    onClicked: {
        player.volume = volume;
        player.play(event);
    }

    FeedbackSounds {
        id: player
        objectName: "soundPreviewPlayer"
        theme: ActiveTheme.theme
        // The page's values, not the saved ones; heard even in Do not disturb.
        followSettings: false
        gated: false
    }
}
