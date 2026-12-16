// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The glass pie drawn as one picture while it turns into a control (the morph
// approved 2026-12-16): the gaps between its slices close into one ring with
// the chosen slice still in the accent, a light runs round the ticks while the
// control is not there yet, and the ring gives way to the control. All of it
// is uniforms of one shader, moved by animators: it keeps going while the GUI
// thread is busy making the control, which is the point of it.
//
// It must be in the scene before it is needed, and started in a step that ends
// without that work: an animator starts with the next frame both threads share.

import QtQuick
import org.ticktock.themes

ShaderEffect {
    id: ring

    /// The active theme (Theme).
    required property var theme
    /// The pie's level as the engine gave it when the slice was chosen, its
    /// chosen slice, and the control's level (its place and size).
    property var from: null
    property var slice: null
    property var to: null
    property real zoom: 1
    /// The look keeps a tick ring round this control (the reel): the disc and
    /// its ticks stay to the end, for that ring to take over. Else they go.
    property bool stays: false
    /// Milliseconds, the person's speed included. PLACEHOLDER: the motion
    /// study's, approved as shown; ThemedLook gives the theme's own. Real, not
    /// int: an int property reaches a float uniform as its bits.
    property real gatherMs: 200
    property int becomeMs: 320
    property int returnMs: 360
    /// The light's way from the chosen slice round to the far side, once.
    property real roundMs: 360

    /// Whether this can be drawn here. Not on Qt Quick's software renderer,
    /// not without the compiled shader, not when the driver refuses it: the
    /// morph is then a cross-fade.
    readonly property bool usable: ModuleInfo.shaders && GraphicsInfo.api !== GraphicsInfo.Software && GraphicsInfo.api !== GraphicsInfo.Unknown
        && status !== ShaderEffect.Error

    /// The slice was chosen: gather, then hold for as long as it takes.
    function gather() {
        stop();
        holds = 1;
        becomeAt = 0;
        clock = 0;
        visible = true;
        forward.start();
    }
    /// The control is there: give way to it.
    function become() {
        becoming.start();
    }
    /// Changed their mind before the control was there: back from where the
    /// gather is, `elapsed` ms after the choice.
    function undo(elapsed) {
        stop();
        holds = 0;
        becomeAt = 0;
        clock = Math.min(elapsed, gatherMs);
        undoing.from = clock;
        undoing.duration = Math.max(1, clock);
        visible = true;
        undoing.start();
    }
    /// The way back, from the control to the pie.
    function giveBack() {
        stop();
        holds = 0;
        clock = 2 * gatherMs;
        becomeAt = 1;
        visible = true;
        back.start();
    }
    /// Over at once, wherever it was.
    function stop() {
        forward.stop();
        becoming.stop();
        back.stop();
        undoing.stop();
        visible = false;
    }
    /// The last motion has run its course (not after stop()).
    signal done

    // One clock for the gather and the hold, so nothing has to be started in
    // between, when the GUI thread may be busy. A minute is longer than any wait.
    UniformAnimator { id: forward; target: ring; uniform: "clock"; from: 0; to: 60000; duration: 60000 }
    UniformAnimator { id: becoming; target: ring; uniform: "becomeAt"; from: 0; to: 1; duration: ring.becomeMs; onFinished: { ring.stop(); ring.done(); } }
    UniformAnimator { id: undoing; target: ring; uniform: "clock"; to: 0; onFinished: { ring.stop(); ring.done(); } }
    // The study's way back: the control folds in the first 70 % of it, the
    // ring opens into slices in the second half. The shader keeps both to 0..1.
    ParallelAnimation {
        id: back
        UniformAnimator { target: ring; uniform: "becomeAt"; from: 1; to: -0.3 / 0.7; duration: ring.returnMs }
        UniformAnimator { target: ring; uniform: "clock"; from: 2 * ring.gatherMs; to: 0; duration: ring.returnMs }
        onFinished: { ring.stop(); ring.done(); }
    }

    readonly property var shapeSpec: theme.shape
    readonly property var colors: theme.colors
    readonly property var shadowSpec: shapeSpec.shadow ?? null
    readonly property real reach: Math.max(shapeSpec.discOuter ?? 1, shadowSpec ? shadowSpec.size + shadowSpec.blur + shadowSpec.offsetY : 0) + 0.02
    readonly property rect area: {
        if (!from || !to)
            return Qt.rect(0, 0, 0, 0);
        const r = Math.max(from.radius, to.radius) * reach;
        const x = Math.min(from.x, to.x) - r, y = Math.min(from.y, to.y) - r;
        const s = Math.max(Math.max(from.x, to.x) + r - x, Math.max(from.y, to.y) + r - y);
        return Qt.rect(Math.floor(x), Math.floor(y), Math.ceil(s) + 1, Math.ceil(s) + 1);
    }
    x: area.x
    y: area.y
    width: area.width
    height: area.width
    visible: false

    // ---- the shader's uniforms ----
    property real clock: 0
    property real holds: 1
    property real becomeAt: 0
    /// 1: the ring draws the chosen slice; 0: the control's MorphPiece does.
    property real amber: 1
    readonly property real side: width
    readonly property real px: 1 / Screen.devicePixelRatio
    readonly property real radius: from ? from.radius : 1
    readonly property real radiusTo: to ? to.radius : 1
    readonly property bool hubless: from !== null && from !== undefined && from.hubless === true
    readonly property real hubRadius: !from ? 1 : hubless ? Math.max(from.innerRadius, from.anchorRadius ?? 0, from.hubRadius) : Math.max(from.hubRadius, from.innerRadius)
    // As ThemedLook's sliceR0 and discR0.
    readonly property real innerFrom: !from ? 1 : (from.anchorRadius ?? 0) > 0 && from.innerRadius <= 0 ? 0 : from.innerRadius + inset
    readonly property real holeFrom: hubless ? from.innerRadius : 0
    readonly property real hubFrom: hubless ? 0 : 1
    readonly property real leaves: stays ? 0 : 1
    /// Sixteen numbers as the shader's mat4, one column after another.
    function sixteen(of) {
        const v = [];
        for (let i = 0; i < 16; ++i)
            v.push(from && i < from.slices.length ? of(from.slices[i]) : 0);
        return Qt.matrix4x4(v[0], v[4], v[8], v[12], v[1], v[5], v[9], v[13], v[2], v[6], v[10], v[14], v[3], v[7], v[11], v[15]);
    }
    /// More slices than that cannot be told apart.
    readonly property int most: 16
    readonly property matrix4x4 tones: sixteen(s => s.gap === true ? 3 : s.control === "pull" ? 2 : s.flip === true && s.checked === true ? 1 : 0)
    readonly property matrix4x4 strengths: sixteen(s => s.enabled === false ? shapeSpec.dimmedOpacity ?? 0.35 : 1)
    readonly property color danger: colors.danger ?? colors.fill
    readonly property real hubTo: to ? to.hubRadius : 1
    readonly property real inset: (shapeSpec.sliceInset ?? 0) * zoom
    readonly property real outer: shapeSpec.discOuter ?? 1
    readonly property real unit: zoom
    readonly property real count: from ? from.slices.length : 1
    // A full pie's first slice is centred on 12 o'clock: it starts before it.
    readonly property real start: from && from.slices.length > 0 ? from.slices[0].from : 0
    readonly property real span: from ? from.span : 360
    readonly property real chosen: slice ? slice.center : 0
    readonly property real gap: shapeSpec.sliceGap ?? 0
    readonly property real glass: theme.texture.opacity ?? 1
    readonly property real edge: shapeSpec.edgeWidth * zoom
    readonly property real ticks: shapeSpec.ticks?.count ?? 60
    readonly property vector4d band: Qt.vector4d(shapeSpec.ticks?.band?.from ?? 0, shapeSpec.ticks?.band?.to ?? 0, shapeSpec.ticks?.boundary?.from ?? 0, shapeSpec.ticks?.boundary?.to ?? 0)
    readonly property vector4d widths: Qt.vector4d((shapeSpec.ticks?.width ?? 1) * zoom, (shapeSpec.ticks?.boundary?.width ?? 0) * zoom, Math.max(1, shapeSpec.edgeWidth) * zoom, zoom)
    readonly property vector4d shade: shadowSpec ? Qt.vector4d(shadowSpec.size, shadowSpec.blur, shadowSpec.offsetY, 0) : Qt.vector4d(0, 0, 0, 0)
    readonly property point middle: from ? Qt.point(from.x - x, from.y - y) : Qt.point(0, 0)
    readonly property point middleTo: to ? Qt.point(to.x - x, to.y - y) : Qt.point(0, 0)
    readonly property color surface: colors.surface
    readonly property color surfaceEdge: colors.surfaceEdge
    readonly property color fill: colors.fill
    readonly property color fillEdge: colors.fillEdge
    readonly property color accent: colors.accent
    readonly property color tick: colors.tick
    readonly property color tickMinor: colors.tickMinor
    readonly property color hub: colors.hub
    readonly property color hubEdge: colors.hubEdge
    readonly property color shadow: colors.shadow ?? "transparent"
    /// The light on the ticks: the accent, halfway to the flash.
    readonly property color glow: Qt.alpha(Qt.tint(colors.accent, Qt.alpha(colors.flash ?? colors.accent, 0.45)), 0.95)

    fragmentShader: ModuleInfo.shaders ? "qrc:/ticktock-themes/shaders/morphring.frag.qsb" : ""
}
