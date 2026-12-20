// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's startup dial: 60 ticks that fill clockwise with `fill`, the hand
// gliding after it, and a glow left on each tick the fill passes (the startup
// study's rules, in real time instead of 50 steps a second). The login screen
// and the Plasma splash draw it; Plymouth has the same rules in its script.
// `still` is Ember Still: no hand, no ripple, no glow; the hub breathes.
// With a `time` it is a clock, as on the lock screen: the hand is the minute
// hand, an hour hand joins it, and nothing in it moves by itself.
// Centred on its own (0, 0).

import QtQuick
import "Geometry.js" as Geometry

Item {
    id: dial

    /// Its radius, in this item's units.
    property real radius: Geometry.dial.radius
    /// How much of the ring is lit, 0 to 1. Set it, or animate it.
    property real fill: 0
    property bool still: false
    /// Minutes since midnight, where it is a clock; else -1.
    property real time: -1
    readonly property bool clock: time >= 0
    /// Where the hand points, 0 to 1 of a turn.
    readonly property alias shown: state.shown

    /// A light once round the ticks, clockwise from 12.
    function ripple() {
        if (!still) {
            state.rippleAt = 0;
            state.moving = true;
        }
    }
    /// The hand and the ring at `fill` at once, without gliding there.
    function settle() {
        state.shown = fill;
        state.crossed = Math.floor(fill * 60);
        state.paint();
    }

    readonly property real unit: radius / Geometry.dial.radius
    readonly property var g: Geometry.dial

    QtObject {
        id: state
        property real shown: 0
        property int crossed: 0
        property real rippleAt: -1
        property bool moving: true
        property var flash: new Array(60).fill(0)

        function paint() {
            for (let k = 0; k < 60; ++k) {
                const tick = ticks.itemAt(k);
                if (tick) {
                    tick.lit = Math.max(0, Math.min(1, dial.fill * 60 - k));
                    tick.hot = flash[k];
                }
            }
        }
        function step(dt) {
            let busy = false;
            if (rippleAt >= 0) {
                const from = Math.floor(60 * rippleAt / Geometry.ms.ripple);
                rippleAt += dt;
                const to = Math.min(60, Math.floor(60 * rippleAt / Geometry.ms.ripple));
                for (let k = from; k < to; ++k)
                    flash[k] = 1;
                if (to >= 60)
                    rippleAt = -1;
                busy = true;
            }
            const gap = dial.fill - shown;
            shown = Math.abs(gap) < 0.0005 ? dial.fill : shown + gap * (1 - Math.exp(-dt / Geometry.ms.handLag));
            busy = busy || shown !== dial.fill;
            const passed = Math.floor(dial.fill * 60);
            if (!dial.still)
                for (let k = crossed; k < passed && k < 60; ++k)
                    flash[k] = 1;
            crossed = passed;
            for (let k = 0; k < 60; ++k) {
                if (flash[k] > 0) {
                    flash[k] = Math.max(0, flash[k] - dt / Geometry.ms.flash);
                    busy = true;
                }
            }
            paint();
            moving = busy;
        }
    }
    onFillChanged: state.moving = true
    FrameAnimation {
        // Asleep while nothing moves: the login screen can wait for hours.
        running: state.moving && dial.visible
        onTriggered: state.step(Math.min(100, frameTime * 1000))
    }

    Rectangle {
        antialiasing: true
        width: 2 * dial.g.disc.radius * dial.unit; height: width; radius: width / 2
        x: -radius; y: -radius
        color: dial.g.disc.fill
        border.color: dial.g.disc.edge
        border.width: dial.g.disc.edgeWidth * dial.unit
    }
    Repeater {
        id: ticks
        model: dial.g.ticks.count
        onItemAdded: state.moving = true
        Item {
            id: tick
            required property int index
            property real lit: 0
            property real hot: 0
            readonly property var kind: index % dial.g.ticks.majorEvery === 0 ? dial.g.ticks.major : dial.g.ticks.minor
            readonly property real w: kind.width * dial.unit
            readonly property real h: (dial.g.ticks.outer - kind.inner + kind.width) * dial.unit // its round ends included
            rotation: index * 360 / dial.g.ticks.count
            transformOrigin: Item.TopLeft
            component Bar: Rectangle {
                antialiasing: true
                x: -tick.w / 2
                y: -(dial.g.ticks.outer + tick.kind.width / 2) * dial.unit
                width: tick.w; height: tick.h; radius: width / 2
            }
            Bar { color: dial.g.ticks.rest }
            Bar { color: dial.g.ticks.lit; opacity: tick.lit; visible: opacity > 0.002 }
            Image {
                // The glow: the tick in amber, blurred (images/tick-glow-*).
                readonly property real pad: 4 * dial.g.ticks.glow * dial.unit
                visible: tick.hot > 0.002
                opacity: 0.9 * tick.hot
                source: "images/tick-glow-" + (tick.kind === dial.g.ticks.major ? "major" : "minor") + ".png"
                smooth: true; mipmap: true
                x: -tick.w / 2 - pad
                y: -(dial.g.ticks.outer + tick.kind.width / 2) * dial.unit - pad
                width: tick.w + 2 * pad; height: tick.h + 2 * pad
            }
            Bar { color: dial.g.ticks.hot; opacity: tick.hot; visible: opacity > 0.002 }
        }
    }
    Rectangle {
        id: hourHand
        objectName: "hourHand"
        antialiasing: true
        visible: dial.clock
        width: dial.g.hour.width * dial.unit
        height: dial.g.hour.length * dial.unit + width
        radius: width / 2
        x: -width / 2
        y: -height + width / 2
        color: dial.g.hour.color
        transform: Rotation {
            origin.x: hourHand.width / 2
            origin.y: hourHand.height - hourHand.width / 2
            angle: dial.time / 2 % 360
        }
    }
    Rectangle {
        id: hand
        objectName: "hand"
        antialiasing: true
        visible: !dial.still || dial.clock
        width: dial.g.hand.width * dial.unit
        height: dial.g.hand.length * dial.unit + width
        radius: width / 2
        x: -width / 2
        y: -height + width / 2
        color: dial.g.hand.color
        transform: Rotation {
            origin.x: hand.width / 2
            origin.y: hand.height - hand.width / 2
            angle: dial.clock ? dial.time * 6 % 360 : 360 * state.shown
        }
    }
    Rectangle {
        id: hub
        antialiasing: true
        width: 2 * dial.g.hub.radius * dial.unit; height: width; radius: width / 2
        x: -radius; y: -radius
        color: dial.g.hub.color
        // Drawn by the render thread, so it goes on while the login works.
        SequentialAnimation on opacity {
            running: dial.still && dial.visible && !dial.clock
            loops: Animation.Infinite
            OpacityAnimator { from: 0.8; to: 1; duration: Geometry.ms.breath / 4; easing.type: Easing.OutSine }
            OpacityAnimator { from: 1; to: 0.6; duration: Geometry.ms.breath / 2; easing.type: Easing.InOutSine }
            OpacityAnimator { from: 0.6; to: 0.8; duration: Geometry.ms.breath / 4; easing.type: Easing.InSine }
        }
    }
}
