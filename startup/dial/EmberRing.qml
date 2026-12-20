// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The dial's 60 ticks alone: the lock screen's ring of seconds round its large
// time, and the ring round the picture that this shrinks into (tick-tock-shell,
// docs/lock-screen.md). `marks` shows the hour and the minute on its rim, so it
// is still a clock. It draws only when something in it changes: no glow, no
// clock of its own.
// Centred on its own (0, 0).

import QtQuick
import "Geometry.js" as Geometry

Item {
    id: ring

    /// The ticks' outer ends, in this item's units; the rest are as long and as
    /// wide as they are drawn.
    property real radius: 100
    property real minorLength: 9
    property real majorLength: 15
    property real minorWidth: 2
    property real majorWidth: 3
    /// How many ticks are lit, clockwise from 12, and how strongly.
    property int lit: 0
    property real litStrength: 1
    /// The last of them stands out, as a second hand's place.
    property bool leads: false
    /// The ticks that are not lit, and those that are.
    property color rest: Geometry.dial.ticks.rest
    property color color: Geometry.dial.ticks.lit
    /// Minutes since midnight, marked on the rim as far as `marks` (0 to 1).
    property real time: 0
    property real marks: 0

    Repeater {
        model: 60
        Item {
            id: tick
            required property int index
            readonly property bool major: index % Geometry.dial.ticks.majorEvery === 0
            readonly property bool on: index < ring.lit
            rotation: 6 * index
            transformOrigin: Item.TopLeft
            component Bar: Rectangle {
                antialiasing: true
                width: tick.major ? ring.majorWidth : ring.minorWidth
                height: tick.major ? ring.majorLength : ring.minorLength
                x: -width / 2
                y: -ring.radius
                radius: width / 2
            }
            Bar { color: ring.rest; opacity: tick.on ? 1 - ring.litStrength : 1; visible: opacity > 0 }
            Bar {
                visible: tick.on && opacity > 0
                color: ring.color
                opacity: ring.litStrength * (ring.leads && tick.index !== ring.lit - 1 ? Geometry.lock.ring.trail : 1)
            }
        }
    }
    component Mark: Item {
        id: mark
        required property var place
        property alias color: bar.color
        visible: ring.marks > 0
        opacity: ring.marks
        Rectangle {
            id: bar
            readonly property real k: ring.radius / Geometry.lock.ring.radius
            antialiasing: true
            width: mark.place.width * k
            height: mark.place.length * k
            radius: width / 2
            x: -width / 2
            y: -ring.radius - mark.place.out * k
        }
    }
    Mark {
        objectName: "hourMark"
        place: Geometry.lock.ring.hour
        color: Geometry.dial.hour.color
        rotation: ring.time / 2 % 360
    }
    Mark {
        objectName: "minuteMark"
        place: Geometry.lock.ring.minute
        color: Geometry.dial.hand.color
        rotation: ring.time * 6 % 360
    }
}
