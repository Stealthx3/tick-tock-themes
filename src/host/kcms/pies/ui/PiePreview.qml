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
    /// The pie's id in System Settings ("home", a submenu "window.move-to"),
    /// and each menu item's id in the live pie (PieEditor.liveIds): the
    /// preview dims what the live pie dimmed when last shown (audit LW-40).
    property string pieId: ""
    property var liveIds: []
    /// What the live pie dimmed when last shown, id -> reason: the slice
    /// list reads it out, as the preview is one picture.
    property var dims: ({})
    readonly property alias controller: pie

    /// The menu with the slices the live pie dims set disabled. Read at each
    /// show: the record has no signal, and every edit shows the pie again.
    function dimmedMenu() {
        if (pieId === "" || liveIds.length === 0) {
            dims = {};
            return menu;
        }
        const dot = pieId.indexOf(".");
        const dimmed = pie.dimmedSlices(dot < 0 ? pieId : pieId.slice(0, dot), dot < 0 ? [] : [pieId.slice(dot + 1)]);
        dims = dimmed;
        if (Object.keys(dimmed).length === 0)
            return menu;
        const doc = JSON.parse(menu);
        doc.menu.items.forEach((item, i) => {
            if (item.gap !== true && liveIds[i] && dimmed[liveIds[i]] !== undefined)
                item.enabled = false;
        });
        return JSON.stringify(doc);
    }

    function show() {
        pie.dismiss();
        if (menu === "" || width <= 0)
            return;
        const shown = dimmedMenu();
        if (fan.start === undefined) {
            pie.summonJson(shown, width / 2, height / 2, PieController.NodeChain, false, false);
            return;
        }
        // The apex sits opposite the fan's center line, so the fan fills the box.
        const corner = fan.corner === true;
        const direction = (fan.start + (corner ? 45 : 90)) * Math.PI / 180;
        pie.summonFanJson(shown, width * (0.5 - 0.3 * Math.sin(direction)), height * (0.5 + 0.3 * Math.cos(direction)),
                          corner ? PieController.CornerFan : PieController.EdgeFan, fan.start, fan.hubless === true, -1,
                          PieController.NodeChain, false, false);
    }

    clip: true
    enabled: false
    onMenuChanged: Qt.callLater(show)
    onFanChanged: Qt.callLater(show)
    onPieIdChanged: Qt.callLater(show)
    onLiveIdsChanged: Qt.callLater(show)
    onWidthChanged: Qt.callLater(show)

    PieController {
        id: pie
        screen: Qt.rect(0, 0, preview.width, preview.height)
        rememberZoom: false
        // The preview summons the live pie's id: it must never replace the
        // live pie's record of what it dims.
        recordDims: false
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
