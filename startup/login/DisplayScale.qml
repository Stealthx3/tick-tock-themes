// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The display's real scale, to have the dial as large as the boot splash's, which
// is in device pixels. Screen's is a whole number on Wayland, rounded up: 2 at
// 125 %. So it is measured, once the window has been on the screen: a picture of
// an item is as wide as the item in device pixels. (Below 1 Qt has 1.)

import QtQuick

Item {
    id: scale

    /// Device pixels for one of the display's own; Screen's until it is measured.
    property real value: Screen.devicePixelRatio
    /// It is measured, or can't be.
    property bool ready: false

    width: 1000
    height: 1

    Connections {
        target: scale.ready || picture.asked ? null : scale.Window.window
        function onFrameSwapped() {
            picture.asked = true;
            if (!scale.grabToImage(result => picture.taken = result))
                scale.ready = true;
        }
    }
    Image {
        id: picture
        property bool asked: false
        property var taken: null // its address is good for as long as this is kept
        visible: false
        cache: false
        source: taken ? taken.url : ""
        onStatusChanged: {
            if (picture.status === Image.Ready)
                scale.value = implicitWidth / scale.width;
            if (picture.status === Image.Ready || picture.status === Image.Error)
                scale.ready = true;
        }
    }
}
