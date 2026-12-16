// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// What is behind Ember's startup dial: its wallpaper, dimmed. The boot splash's
// own picture, stretched to the screen as Plymouth does. Not an SVG: SDDM runs
// without Qt's SVG plugin.

import QtQuick
import "Geometry.js" as Geometry

Image {
    readonly property bool twice: Geometry.radiusFor(Math.round(height * Screen.devicePixelRatio)) > Geometry.dial.radius
    source: Qt.resolvedUrl("images/wallpaper-dim" + (twice ? "@2x" : "") + ".png")
    fillMode: Image.Stretch
}
