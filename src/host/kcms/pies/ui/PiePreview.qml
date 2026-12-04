// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A pie drawn by the real engine in the active theme's look. It takes no
// input. Fans are previewed as full pies (PLACEHOLDER).

import QtQuick
import org.ticktock.pieengine
import org.ticktock.themes

Item {
    id: preview

    property string menu: ""
    readonly property alias controller: pie

    function show() {
        pie.dismiss();
        if (menu !== "" && width > 0)
            pie.summonJson(menu, width / 2, height / 2, PieController.NodeChain, false, false);
    }

    clip: true
    enabled: false
    onMenuChanged: Qt.callLater(show)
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
            }
        }
    }
}
