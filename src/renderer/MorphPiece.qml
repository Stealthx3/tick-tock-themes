// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The amber piece: the slice a control was opened from, turning into the
// control's own accent part (the morph approved 2026-12-16). A control's view
// places one where that part is, says where it ends with `rest` (a sector) or
// `bar` (a bar in the hub), and leaves it there as the part itself. It starts
// exactly where MorphRing has the slice, and is moved by animators, so nothing
// is built again and a busy GUI thread does not stop it.
//
//     MorphPiece {
//         theme: ActiveTheme.theme
//         center: control.center; controlRadius: control.radius; controlHubRadius: control.hubRadius
//         rest: Qt.vector4d(90, 7, bandOuter, radius * 0.97)
//     }
//
// Angles are degrees clockwise from 12 o'clock.

import QtQuick
import org.ticktock.themes

ShaderEffect {
    id: piece

    /// The active theme (Theme).
    required property var theme
    /// The control's place and size, in this item's parent.
    required property point center
    required property real controlRadius
    required property real controlHubRadius
    /// Where the piece ends: angle, half its span, inner and outer radius.
    property vector4d rest: Qt.vector4d(0, 0, 0, 0)
    /// Or a bar: its centre from the control's, its width and height. A width
    /// of 0 is none.
    property vector4d bar: Qt.vector4d(0, 0, 0, 0)
    /// Which part of the motion it moves in, 0 to 1 of `becomeMs`; (2, 3) is
    /// never: it stays where the slice is (and fades, for a colour wheel).
    property vector2d moves: Qt.vector2d(0, 1)
    /// Which part it fades in, and the opacity it fades to (1: it stays).
    property vector3d fades: Qt.vector3d(0, 1, 1)
    /// What draws it is scaled by this already (a control's zoom).
    property real drawnScale: 1

    /// The pie it comes from: its level as the engine gives it, the chosen
    /// slice, and the pie's zoom. Null: it is simply there, at its end.
    property var from: null
    property var slice: null
    property real zoom: 1
    property real gatherMs: 200 // real: it is a uniform
    property int becomeMs: 320
    property int returnMs: 360

    /// Starts where the ring is `elapsed` ms after the choice.
    function become(elapsed) {
        stop();
        becomeAt = 0;
        clock = elapsed;
        clocked.from = elapsed;
        moving.start();
    }
    /// Back into the slice it came from.
    function giveBack() {
        stop();
        becomeAt = 1;
        clock = 2 * gatherMs;
        back.start();
    }
    /// At its end at once.
    function settle() {
        stop();
        becomeAt = 1;
    }
    function stop() {
        moving.stop();
        back.stop();
    }

    ParallelAnimation {
        id: moving
        UniformAnimator { target: piece; uniform: "becomeAt"; from: 0; to: 1; duration: piece.becomeMs }
        UniformAnimator { id: clocked; target: piece; uniform: "clock"; to: from + piece.becomeMs; duration: piece.becomeMs }
    }
    // As MorphRing's way back: both keep the same time.
    ParallelAnimation {
        id: back
        UniformAnimator { target: piece; uniform: "becomeAt"; from: 1; to: -0.3 / 0.7; duration: piece.returnMs }
        UniformAnimator { target: piece; uniform: "clock"; from: 2 * piece.gatherMs; to: 0; duration: piece.returnMs }
    }

    // Both places in it, whole: the pie may be at a screen edge.
    readonly property point pieCenter: from ? Qt.point(from.x, from.y) : center
    readonly property real reach: Math.max(controlRadius, rest.w, from ? from.radius : 0) + 2
    x: Math.floor(Math.min(center.x, pieCenter.x) - reach)
    y: Math.floor(Math.min(center.y, pieCenter.y) - reach)
    width: Math.ceil(Math.max(Math.abs(center.x - pieCenter.x), Math.abs(center.y - pieCenter.y)) + 2 * reach) + 1
    height: width

    // ---- the shader's uniforms ----
    property real becomeAt: 1
    property real clock: gatherMs
    readonly property real side: width
    readonly property real px: 1 / (Screen.devicePixelRatio * Math.max(0.01, drawnScale))
    readonly property real radius: from ? from.radius : controlRadius
    readonly property real radiusTo: controlRadius
    readonly property real hubRadius: from ? Math.max(from.hubRadius, from.innerRadius) : controlHubRadius
    readonly property real hubTo: controlHubRadius
    readonly property real inset: (theme.shape.sliceInset ?? 0) * zoom
    readonly property real innerFrom: !from ? controlHubRadius + inset : (from.anchorRadius ?? 0) > 0 && from.innerRadius <= 0 ? 0 : from.innerRadius + inset
    readonly property real count: from ? from.slices.length : 1
    readonly property real start: from && from.slices.length > 0 ? from.slices[0].from : 0
    readonly property real span: from ? from.span : 360
    readonly property real chosen: slice ? slice.center : 0
    readonly property real gap: theme.shape.sliceGap ?? 0
    readonly property point middle: Qt.point(pieCenter.x - x, pieCenter.y - y)
    readonly property point middleTo: Qt.point(center.x - x, center.y - y)
    property color accent: theme.colors.accent

    fragmentShader: ModuleInfo.shaders ? "qrc:/ticktock-themes/shaders/morphpiece.frag.qsb" : ""
}
