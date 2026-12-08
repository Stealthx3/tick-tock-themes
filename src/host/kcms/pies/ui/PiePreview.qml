// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A pie drawn by the real engine in the active theme's look. It takes no
// input.

import QtQuick
import org.ticktock.pieengine
import org.ticktock.themes

Item {
    id: preview

    property string menu: ""
    /// {start, hubless, corner} for a fan; empty: a full pie.
    property var fan: ({})
    readonly property alias controller: pie

    function show() {
        pie.dismiss();
        if (menu === "" || width <= 0)
            return;
        if (fan.start === undefined) {
            pie.summonJson(menu, width / 2, height / 2, PieController.NodeChain, false, false);
            return;
        }
        // The apex sits opposite the fan's center line, so the fan fills the box.
        const corner = fan.corner === true;
        const direction = (fan.start + (corner ? 45 : 90)) * Math.PI / 180;
        pie.summonFanJson(menu, width * (0.5 - 0.3 * Math.sin(direction)), height * (0.5 + 0.3 * Math.cos(direction)),
                          corner ? PieController.CornerFan : PieController.EdgeFan, fan.start, fan.hubless === true, -1,
                          PieController.NodeChain, false, false);
    }

    clip: true
    enabled: false
    onMenuChanged: Qt.callLater(show)
    onFanChanged: Qt.callLater(show)
    onWidthChanged: Qt.callLater(show)

    PieController {
        id: pie
        screen: Qt.rect(0, 0, preview.width, preview.height)
        rememberZoom: false
    }
    PieView {
        // Scaled so the whole disc fits the preview.
        anchors.fill: parent
        controller: pie
        motionScale: 0
        look: Component {
            ThemedLook {
                theme: ActiveTheme.theme
                soundMuted: true // a preview redraws on every edit
                inert: true // the Loader is the named picture; the list names the slices
            }
        }
    }
}
