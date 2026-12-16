// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Uncovers a part of a control both ways round from the slice it was opened
// from, as it becomes the control (the morph approved 2026-12-16): a color
// wheel's hues, a dial's ridges one after another. It shows a picture of the
// part meanwhile and the part itself before and after, so nothing is built
// again and a busy GUI thread does not stop it. Beside MorphPiece in a
// control's view, with the same three calls.
//
//     MorphSweep {
//         part: hues
//         center: control.center; radius: control.radius
//         angle: slice.center; halfFrom: 22.5
//         opens: Qt.vector2d(0.05, 0.8)
//     }
//
// Angles are degrees clockwise from 12 o'clock.

import QtQuick
import org.ticktock.themes

ShaderEffect {
    id: sweep

    /// What it uncovers: an item in the same place as this one's parent.
    required property Item part
    /// The control's place and how far the part reaches from it.
    required property point center
    required property real radius
    /// The chosen slice: its middle and half its span.
    property real angle: 0
    property real halfFrom: 180
    /// In which part of the motion (0 to 1 of `becomeMs`) two edges run round
    /// from the slice to the far side. (-1, 0): they are there already.
    property vector2d opens: Qt.vector2d(-1, 0)
    /// Or place by place: when one at the slice (x) and one opposite it (y)
    /// begins to show, and when it is all there.
    property vector2d begins: Qt.vector2d(-1, -1)
    property vector2d ends: Qt.vector2d(0, 0)
    /// As a place shows, it grows from the first radius in to the second.
    property vector2d grows: Qt.vector2d(0, 0)
    /// Nothing of it shows nearer the centre than this: the hub's place, while
    /// the pie's own hub is still seen there.
    property real hole: 0
    property int becomeMs: 320
    property int returnMs: 360

    /// It can be drawn here; else show the part as it is.
    readonly property bool usable: ModuleInfo.shaders && GraphicsInfo.api !== GraphicsInfo.Software && GraphicsInfo.api !== GraphicsInfo.Unknown
        && status !== ShaderEffect.Error

    /// Covers the part, before `become`.
    function cover() {
        stop();
        becomeAt = 0;
        visible = usable;
    }
    function become() {
        cover();
        moving.start();
    }
    function giveBack() {
        stop();
        becomeAt = 1;
        visible = usable;
        back.start();
    }
    /// All of it is there at once.
    function settle() {
        stop();
        becomeAt = 1;
        visible = false;
    }
    function stop() {
        moving.stop();
        back.stop();
    }

    UniformAnimator { id: moving; target: sweep; uniform: "becomeAt"; from: 0; to: 1; duration: sweep.becomeMs }
    // As MorphRing's way back.
    UniformAnimator { id: back; target: sweep; uniform: "becomeAt"; from: 1; to: -0.3 / 0.7; duration: sweep.returnMs }

    visible: false
    // On whole device pixels, so the picture is as sharp as the part.
    readonly property real ratio: Screen.devicePixelRatio
    x: Math.floor((center.x - radius - 2) * ratio) / ratio
    y: Math.floor((center.y - radius - 2) * ratio) / ratio
    width: Math.ceil((2 * radius + 5) * ratio) / ratio
    height: width

    // ---- the shader's uniforms ----
    property real becomeAt: 1
    readonly property real side: width
    readonly property real px: 1 / ratio
    readonly property point middle: Qt.point(center.x - x, center.y - y)
    readonly property var source: picture
    ShaderEffectSource {
        id: picture
        visible: false // only a texture for the shader
        sourceItem: sweep.usable ? sweep.part : null
        sourceRect: Qt.rect(sweep.x, sweep.y, sweep.width, sweep.height)
        hideSource: sweep.visible
    }

    fragmentShader: ModuleInfo.shaders ? "qrc:/ticktock-themes/shaders/morphsweep.frag.qsb" : ""
}
