// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The themed look: draws what the pie engine has laid out, in the shape,
// colors, texture, motion and sound of a theme (docs/theme-format.md). It is a
// look for the engine's PieView (tick-tock-pie-engine, docs/looks.md): it reads
// the controller and never calls its intents, so slice order, directions, hit
// targets and actions are the engine's whatever the theme (rule 1.19).
//
// Drawn shape families: "glass-disc" (Ember, the default look, rule 1.17) and
// "petals" (Petal, artbook pp. 27 and 28). Textures are painted by TextureFill. The other families the format
// names are drawn as the glass disc until they are built (docs/status.md).
//
// Menu format version 2 (tick-tock-pie-engine docs/looks.md): reels and
// controls opened in the pie's place (forms Reel and Control) are drawn by
// tick-tock-controls, and the levels they replaced are hidden; this look
// draws neither. Flip slices show their on state in the accent.

import QtQuick
import QtQuick.Shapes
import org.ticktock.pieengine

Item {
    id: look

    required property PieController controller
    /// The All effects speed from PieView: 1 Standard, 0 Off, 2 Slower.
    property real motionScale: 1
    /// Per-effect speeds that override motionScale for one effect (shell
    /// settings list, "Animation speed"): keys "open", "close", "aim",
    /// "hubLabel", "submenu", "zoom"; values as motionScale.
    property var effectSpeeds: ({})
    /// The theme to draw with. Null or not ready: Ember, the default.
    property Theme theme: null
    /// Sound settings, passed to the feedback player.
    property real feedbackVolume: 1
    property var soundLevels: ({})
    property bool soundMuted: false

    readonly property Theme activeTheme: theme && theme.status === Theme.Ready ? theme : defaultTheme
    readonly property alias sounds: feedback
    /// How much the host should blur what is behind the pie (glass), 0 to 1.
    readonly property real backgroundBlur: activeTheme.texture.backgroundBlur ?? 0

    readonly property var colors: activeTheme.colors
    readonly property var shapeSpec: activeTheme.shape
    readonly property var textureSpec: activeTheme.texture
    readonly property var anim: activeTheme.animation
    readonly property string disc: shapeSpec.disc === "petals" ? "petals" : "glass-disc"

    Theme { id: defaultTheme; source: "ember" }

    FeedbackSounds {
        id: feedback
        theme: look.activeTheme
        volume: look.feedbackVolume
        levels: look.soundLevels
        muted: look.soundMuted
    }

    // ---- timing: the theme's Standard durations times the person's speed ----
    function speedOf(effect) {
        return effect in effectSpeeds ? effectSpeeds[effect] : motionScale;
    }
    function ms(motion, effect) {
        const m = anim[motion];
        return m ? Math.round(m.duration * speedOf(effect)) : 0;
    }
    function easingOf(motion) {
        const m = anim[motion];
        return m ? m.easing : Easing.OutCubic;
    }
    function fromOf(motion) {
        const m = anim[motion];
        return m ? m.from : 0;
    }

    // ---- geometry helpers (degrees clockwise from 12 o'clock) ----
    function rad(deg) { return (deg - 90) * Math.PI / 180; }
    function px(cx, r, deg) { return cx + r * Math.cos(rad(deg)); }
    function py(cy, r, deg) { return cy + r * Math.sin(rad(deg)); }
    /// Angular inset, in degrees, of a line `d` pixels from a radius at `r`.
    function insetDeg(d, r) { return r > 0 ? Math.asin(Math.min(1, d / r)) * 180 / Math.PI : 0; }

    /// Levels this look does not draw (menu format version 2).
    function drawnElsewhere(lv) {
        return lv !== null && lv !== undefined && (lv.hidden === true || lv.form === PieController.Reel || lv.form === PieController.Control);
    }

    // ---- what is drawn: the controller's levels, kept through the close ----
    property var shown: []
    property bool closing: false
    property real closeProgress: 1
    property bool _wasOpen: false
    property int _lastAimed: -1
    property int _lastDepth: 0
    property real zoomScale: 1
    property real hubProgress: 1
    property real _lastZoom: 1

    function sync() {
        const levels = controller.levels;
        if (controller.open) {
            if (!_wasOpen) {
                closeAnim.stop();
                closing = false;
                closeProgress = 1;
                shown = []; // a fresh pie: every level blooms again
                _lastAimed = -1;
                _lastDepth = 0;
                _lastZoom = controller.zoom;
                zoomScale = 1;
                hubBloom.restart();
                feedback.play("open");
            } else if (levels.length > _lastDepth) {
                feedback.play("submenu");
            } else if (levels.length < _lastDepth) {
                feedback.play("back");
            }
            if (controller.zoom !== _lastZoom && _lastZoom > 0) {
                zoomAnim.stop();
                zoomScale = _lastZoom / controller.zoom;
                zoomAnim.restart();
                _lastZoom = controller.zoom;
            }
            const aimed = controller.aimedIndex;
            if (aimed >= 0 && (aimed !== _lastAimed || levels.length !== _lastDepth))
                feedback.play("aim");
            _lastAimed = aimed;
            _lastDepth = levels.length;
            shown = levels;
            _wasOpen = true;
        } else if (_wasOpen) {
            _wasOpen = false;
            if (shown.length > 0) {
                closing = true;
                closeAnim.restart();
            }
        }
    }

    Connections {
        target: look.controller
        function onChanged() { look.sync(); }
        function onActivated(path, actionType, actionArgs) { feedback.play("select"); }
        function onToggled(path, checked, binding, actionType, actionArgs) { feedback.play("flip"); }
        function onClosed(reason) {
            if (reason === PieController.Cancelled)
                feedback.play("cancel");
        }
    }
    Component.onCompleted: sync()

    NumberAnimation {
        id: closeAnim
        target: look; property: "closeProgress"; from: 1; to: 0
        duration: look.ms("close", "close")
        easing.type: look.easingOf("close")
        onFinished: { look.closing = false; look.shown = []; look.closeProgress = 1; }
        onStopped: if (look.closeProgress <= 0) { look.closing = false; look.shown = []; look.closeProgress = 1; }
    }
    NumberAnimation {
        id: hubBloom
        target: look; property: "hubProgress"; from: look.fromOf("open"); to: 1
        duration: look.ms("open", "open")
        easing.type: look.easingOf("open")
    }
    NumberAnimation {
        id: zoomAnim
        target: look; property: "zoomScale"; to: 1
        duration: look.ms("zoom", "zoom")
        easing.type: look.easingOf("zoom")
    }

    // Everything drawn sits on one stage, so closing and zoom act on the whole pie.
    Item {
        id: stage
        anchors.fill: parent
        readonly property var root: look.shown.length > 0 ? look.shown[0] : null
        readonly property real closeScale: look.fromOf("close") + (1 - look.fromOf("close")) * look.closeProgress
        opacity: look.closing ? look.closeProgress : 1
        transform: Scale {
            origin.x: stage.root ? stage.root.x : 0
            origin.y: stage.root ? stage.root.y : 0
            xScale: stage.closeScale * look.zoomScale
            yScale: stage.closeScale * look.zoomScale
        }

        // Links between the nodes of a chain.
        Repeater {
            model: look.controller.mode === PieController.NodeChain ? Math.max(0, look.shown.length - 1) : 0
            delegate: Shape {
                required property int index
                readonly property var a: look.shown[index]
                readonly property var b: look.shown[index + 1]
                anchors.fill: parent
                visible: a && b && !a.hidden && !b.hidden && !b.inPlace && !look.drawnElsewhere(b)
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: look.colors.link
                    strokeWidth: 2 * look.controller.zoom
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    startX: a ? a.x : 0; startY: a ? a.y : 0
                    PathLine { x: b ? b.x : 0; y: b ? b.y : 0 }
                }
            }
        }

        Repeater {
            model: look.shown.length
            delegate: Item {
                id: level
                required property int index
                readonly property var lv: look.shown[index] ?? null
                readonly property bool isList: lv !== null && lv.form === PieController.List
                readonly property bool asNode: lv !== null && !lv.newest && look.controller.mode === PieController.NodeChain
                readonly property bool firstLevel: index === 0
                readonly property int sliceCount: lv ? lv.slices.length : 0
                /// 0 to 1: this level's opening (the pie's, or its submenu's).
                property real progress: 0
                anchors.fill: parent
                objectName: "level-" + index
                visible: !look.drawnElsewhere(lv)

                NumberAnimation on progress {
                    id: openAnim
                    from: 0; to: 1
                    duration: level.firstLevel ? look.ms("open", "open") : look.ms("submenu", "submenu")
                    easing.type: level.firstLevel ? look.easingOf("open") : look.easingOf("submenu")
                }

                /// Where one slice is in its own opening, 0 to 1. Bloom: all at
                /// once. Unfold: one after another, clockwise.
                function sliceProgress(i) {
                    if (look.anim.openStyle !== "unfold" || sliceCount < 2)
                        return progress;
                    const stagger = 0.5 / sliceCount;
                    return Math.max(0, Math.min(1, (progress - i * stagger) / (1 - (sliceCount - 1) * stagger)));
                }
                readonly property real fromScale: firstLevel ? look.fromOf("open") : look.fromOf("submenu")

                // ---- a parent node of a chain (artbook p. 19) ----
                Rectangle {
                    visible: level.asNode && !level.isList
                    x: level.lv ? level.lv.x - width / 2 : 0
                    y: level.lv ? level.lv.y - height / 2 : 0
                    width: level.lv ? level.lv.nodeRadius * 2 : 0
                    height: width
                    radius: width / 2
                    color: look.colors.hub
                    border.color: look.colors.accent
                    border.width: 2
                }

                // ---- the glass disc behind a level's slices (Ember) ----
                Shape {
                    id: discShape
                    visible: look.disc === "glass-disc" && !level.isList && !level.asNode && level.lv !== null
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer
                    opacity: level.progress * look.textureSpec.opacity
                    transform: Scale {
                        origin.x: level.lv ? level.lv.x : 0
                        origin.y: level.lv ? level.lv.y : 0
                        xScale: level.fromScale + (1 - level.fromScale) * level.progress
                        yScale: xScale
                    }
                    readonly property real cx: level.lv ? level.lv.x : 0
                    readonly property real cy: level.lv ? level.lv.y : 0
                    readonly property real r0: level.lv ? level.lv.innerRadius : 0
                    readonly property real r1: level.lv ? level.lv.radius : 0
                    readonly property real a0: level.lv ? level.lv.spanStart : 0
                    readonly property real sweep: level.lv ? level.lv.span : 360
                    // The disc band.
                    ShapePath {
                        fillColor: look.colors.surface
                        strokeColor: "transparent"
                        fillRule: ShapePath.OddEvenFill
                        PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r1; radiusY: discShape.r1; startAngle: discShape.a0 - 90; sweepAngle: discShape.sweep; moveToStart: true }
                        PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r0; radiusY: discShape.r0; startAngle: discShape.a0 - 90 + discShape.sweep; sweepAngle: -discShape.sweep; moveToStart: discShape.sweep >= 360 }
                    }
                    // Sheen: light falling across the glass.
                    ShapePath {
                        strokeColor: "transparent"
                        fillRule: ShapePath.OddEvenFill
                        fillGradient: LinearGradient {
                            x1: discShape.cx - discShape.r1; y1: discShape.cy - discShape.r1
                            x2: discShape.cx + discShape.r1 * 0.4; y2: discShape.cy + discShape.r1 * 0.4
                            GradientStop { position: 0; color: Qt.rgba(1, 1, 1, 0.22 * (look.textureSpec.sheen ?? 0)) }
                            GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0) }
                        }
                        PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r1; radiusY: discShape.r1; startAngle: discShape.a0 - 90; sweepAngle: discShape.sweep; moveToStart: true }
                        PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r0; radiusY: discShape.r0; startAngle: discShape.a0 - 90 + discShape.sweep; sweepAngle: -discShape.sweep; moveToStart: discShape.sweep >= 360 }
                    }
                    // Rim.
                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: look.colors.surfaceEdge
                        strokeWidth: look.shapeSpec.edgeWidth * look.controller.zoom
                        PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r1; radiusY: discShape.r1; startAngle: discShape.a0 - 90; sweepAngle: discShape.sweep; moveToStart: true }
                    }
                    // Clock ticks (rule 1.17) and the lines between slices.
                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: look.colors.tick
                        strokeWidth: (look.shapeSpec.ticks ? look.shapeSpec.ticks.width : 1) * look.controller.zoom
                        capStyle: ShapePath.FlatCap
                        PathMultiline {
                            paths: {
                                const t = look.shapeSpec.ticks;
                                if (!t || t.count <= 0 || !level.lv)
                                    return [];
                                const out = [];
                                const band = discShape.r1 - discShape.r0;
                                for (let i = 0; i < t.count; ++i) {
                                    const a = i * 360 / t.count;
                                    const rel = ((a - discShape.a0) % 360 + 360) % 360;
                                    if (discShape.sweep < 360 && rel > discShape.sweep)
                                        continue;
                                    const major = t.majorEvery > 0 && i % t.majorEvery === 0;
                                    const len = band * t.length * (major ? 2 : 1);
                                    const ro = discShape.r1 - band * 0.06;
                                    out.push([Qt.point(look.px(discShape.cx, ro, a), look.py(discShape.cy, ro, a)),
                                              Qt.point(look.px(discShape.cx, ro - len, a), look.py(discShape.cy, ro - len, a))]);
                                }
                                return out;
                            }
                        }
                    }
                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: look.colors.surfaceEdge
                        strokeWidth: Math.max(1, look.shapeSpec.edgeWidth) * look.controller.zoom
                        PathMultiline {
                            paths: {
                                if (!level.lv || level.sliceCount < 2)
                                    return [];
                                const out = [];
                                for (const s of level.lv.slices) {
                                    if (discShape.sweep < 360 && s.from <= discShape.a0 + 0.01)
                                        continue; // a fan's first edge is the rim's end
                                    out.push([Qt.point(look.px(discShape.cx, discShape.r0, s.from), look.py(discShape.cy, discShape.r0, s.from)),
                                              Qt.point(look.px(discShape.cx, discShape.r1, s.from), look.py(discShape.cy, discShape.r1, s.from))]);
                                }
                                return out;
                            }
                        }
                    }
                }

                // ---- slices ----
                Repeater {
                    model: level.isList || level.asNode ? 0 : level.sliceCount
                    delegate: Item {
                        id: slice
                        required property int index
                        readonly property var s: level.lv.slices[index]
                        readonly property var lv: level.lv
                        readonly property real p: level.sliceProgress(index)
                        readonly property bool petals: look.disc === "petals"
                        readonly property real r0: lv.innerRadius
                        readonly property real r1: lv.radius
                        // Petals: the drawn shape is inset by the gap and the
                        // corner radius; the target is still the whole sector.
                        readonly property real corner: petals ? look.shapeSpec.cornerRadius * look.controller.zoom : 0
                        readonly property real gapPx: petals ? r1 * look.shapeSpec.sliceGap * Math.PI / 180 : 0
                        readonly property real inset: corner + gapPx / 2
                        readonly property real ri: r0 + (petals ? inset : 0)
                        readonly property real ro: r1 - (petals ? corner : 0)
                        readonly property real ai0: s.from + (level.sliceCount > 1 || lv.span < 360 ? look.insetDeg(inset, ro) : 0)
                        readonly property real ai1: s.to - (level.sliceCount > 1 || lv.span < 360 ? look.insetDeg(inset, ro) : 0)
                        readonly property real aj0: s.from + (level.sliceCount > 1 || lv.span < 360 ? look.insetDeg(inset, ri) : 0)
                        readonly property real aj1: s.to - (level.sliceCount > 1 || lv.span < 360 ? look.insetDeg(inset, ri) : 0)
                        readonly property bool whole: level.sliceCount === 1 && lv.span >= 360
                        readonly property bool isFlip: s.flip === true
                        // A flip slice shows its state; aiming only outlines it.
                        property real fill: isFlip ? (s.checked ? 1 : 0) : (s.aimed ? 1 : (s.chosen ? 0.35 : 0))
                        property real flash: 0
                        anchors.fill: parent
                        objectName: "slice-" + level.index + "-" + index
                        opacity: (s.enabled ? 1 : 0.35) * p // dimmed in place (rule 2.30)
                        // A petal's parts overlap: while translucent, blend them as one.
                        layer.enabled: petals && opacity < 1
                        layer.samples: 4

                        Behavior on fill {
                            NumberAnimation { duration: slice.s.aimed ? look.ms("aimFill", "aim") : look.ms("aimDrain", "aim"); easing.type: slice.s.aimed ? look.easingOf("aimFill") : look.easingOf("aimDrain") }
                        }
                        readonly property bool aimed: s.aimed
                        onAimedChanged: if (aimed) flashAnim.restart()
                        // The visual partner of the aim sound: the rim flashes on each crossing.
                        SequentialAnimation {
                            id: flashAnim
                            PropertyAction { target: slice; property: "flash"; value: 1 }
                            NumberAnimation { target: slice; property: "flash"; to: 0; duration: look.ms("rimFlash", "aim"); easing.type: look.easingOf("rimFlash") }
                        }

                        transform: [
                            Rotation {
                                origin.x: slice.lv.x; origin.y: slice.lv.y
                                angle: look.anim.openStyle === "unfold" ? -(1 - slice.p) * (slice.s.to - slice.s.from) : 0
                            },
                            Scale {
                                origin.x: slice.lv.x; origin.y: slice.lv.y
                                xScale: level.fromScale + (1 - level.fromScale) * slice.p
                                yScale: xScale
                            }
                        ]

                        // A petal (Petal): a rounded, separate sector. Fill and a
                        // round-joined stroke of the same color round the corners.
                        Shape {
                            visible: slice.petals
                            anchors.fill: parent
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                fillColor: look.colors.surface
                                strokeColor: slice.corner > 0 ? look.colors.surface : "transparent"
                                strokeWidth: slice.corner * 2
                                joinStyle: ShapePath.RoundJoin
                                capStyle: ShapePath.RoundCap
                                fillRule: ShapePath.OddEvenFill
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.ro; radiusY: slice.ro; startAngle: slice.ai0 - 90; sweepAngle: slice.ai1 - slice.ai0; moveToStart: true }
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.ri; radiusY: slice.ri; startAngle: slice.aj1 - 90; sweepAngle: slice.aj0 - slice.aj1; moveToStart: slice.whole }
                                PathLine { x: look.px(slice.lv.x, slice.ro, slice.ai0); y: look.py(slice.lv.y, slice.ro, slice.ai0) }
                            }
                        }
                        // The surface texture over a petal (matte paper grain).
                        TextureFill {
                            visible: slice.petals && (look.textureSpec.grain ?? 0) > 0
                            source: look.textureSpec.image ?? ""
                            strength: look.textureSpec.grain ?? 0
                            centerX: slice.lv.x; centerY: slice.lv.y
                            outerRadius: slice.ro; innerRadius: slice.ri
                            outerFrom: slice.ai0; outerTo: slice.ai1
                            innerFrom: slice.aj0; innerTo: slice.aj1
                            cornerRadius: slice.corner
                        }
                        // The aimed (or chosen) fill in the accent: a whole
                        // sector on the glass disc, the petal itself on petals.
                        Shape {
                            anchors.fill: parent
                            opacity: slice.fill * (slice.s.aimed ? 0.92 : 1)
                            visible: opacity > 0
                            // Fill and rounding stroke overlap: blend them as one.
                            layer.enabled: slice.corner > 0 && opacity < 1
                            layer.samples: 4
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                fillColor: look.colors.accent
                                strokeColor: slice.corner > 0 ? look.colors.accent : "transparent"
                                strokeWidth: slice.corner * 2
                                joinStyle: ShapePath.RoundJoin
                                capStyle: ShapePath.RoundCap
                                fillRule: ShapePath.OddEvenFill
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.ro; radiusY: slice.ro; startAngle: slice.ai0 - 90; sweepAngle: slice.ai1 - slice.ai0; moveToStart: true }
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.ri; radiusY: slice.ri; startAngle: slice.aj1 - 90; sweepAngle: slice.aj0 - slice.aj1; moveToStart: slice.whole }
                                PathLine { x: look.px(slice.lv.x, slice.ro, slice.ai0); y: look.py(slice.lv.y, slice.ro, slice.ai0) }
                            }
                        }
                        // Rim flash.
                        Shape {
                            anchors.fill: parent
                            opacity: slice.isFlip && slice.s.aimed ? 1 : slice.flash
                            visible: opacity > 0
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: look.colors.accent
                                strokeWidth: 3 * look.controller.zoom
                                capStyle: ShapePath.RoundCap
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.r1 + 3 * look.controller.zoom; radiusY: radiusX; startAngle: slice.ai0 - 90; sweepAngle: slice.ai1 - slice.ai0; moveToStart: true }
                            }
                        }

                        // Icon first (rule 1.13), the label as the fallback (1.14).
                        Item {
                            id: mark
                            readonly property real r: (slice.r0 + slice.r1) / 2
                            readonly property real side: Math.min(40 * look.controller.zoom, (slice.r1 - slice.r0) * 0.55)
                            objectName: "mark"
                            x: look.px(slice.lv.x, r, slice.s.center) - width / 2
                            y: look.py(slice.lv.y, r, slice.s.center) - height / 2
                            width: icon.valid ? side : Math.max(40, (slice.r1 - slice.r0) * 1.1)
                            height: icon.valid ? side : label.implicitHeight
                            ThemeIcon {
                                id: icon
                                anchors.fill: parent
                                name: slice.s.icon
                                color: slice.fill > 0.5 ? look.colors.accentLabel : look.colors.label
                                visible: valid
                            }
                            Text {
                                id: label
                                anchors.fill: parent
                                visible: !icon.valid
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                                text: slice.s.label + (slice.s.submenu ? " ›" : "")
                                color: slice.fill > 0.5 ? look.colors.accentLabel : look.colors.label
                                font.pixelSize: Math.max(10, 13 * look.controller.zoom)
                            }
                        }
                    }
                }

                // ---- a list: below the third level (rule 2.23) ----
                Column {
                    visible: level.isList && !level.asNode
                    x: level.lv ? level.lv.x : 0
                    y: level.lv ? level.lv.y : 0
                    opacity: level.progress
                    transform: Scale { yScale: 0.92 + 0.08 * level.progress }
                    Repeater {
                        model: level.isList ? level.sliceCount : 0
                        delegate: Rectangle {
                            required property int index
                            readonly property var s: level.lv.slices[index]
                            width: level.lv.width
                            height: level.lv.rowHeight
                            radius: look.disc === "petals" ? look.shapeSpec.cornerRadius * 0.4 : 0
                            color: s.aimed ? look.colors.accent : Qt.alpha(look.colors.surface, look.textureSpec.opacity)
                            border.color: look.colors.surfaceEdge
                            opacity: s.enabled ? 1 : 0.35
                            Text {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                                text: parent.s.label + (parent.s.submenu ? " ›" : "")
                                color: parent.s.aimed ? look.colors.accentLabel : look.colors.label
                            }
                        }
                    }
                }
            }
        }

        // ---- the aim hand: a thin accent line that follows the pointer and
        // ends in a nub on the rim (default look; motion studies) ----
        Item {
            id: hand
            readonly property var lv: look.shown.length > 0 ? look.shown[look.shown.length - 1] : null
            readonly property real angle: lv ? (Math.atan2(look.controller.pointer.y - lv.y, look.controller.pointer.x - lv.x) * 180 / Math.PI + 90 + 360) % 360 : 0
            visible: lv !== null && lv.form !== PieController.List && !look.drawnElsewhere(lv) && look.shapeSpec.aimHandWidth > 0 && look.controller.aimedIndex >= 0 && !look.closing
            x: lv ? lv.x : 0
            y: lv ? lv.y : 0
            rotation: angle
            Behavior on rotation {
                RotationAnimation { direction: RotationAnimation.Shortest; duration: look.anim.aimHand ? look.anim.aimHand.duration : 0 }
            }
            Rectangle {
                readonly property real w: look.shapeSpec.aimHandWidth * look.controller.zoom
                x: -w / 2
                y: hand.lv ? -hand.lv.radius : 0
                width: w
                height: hand.lv ? hand.lv.radius - hand.lv.hubRadius : 0
                color: look.colors.accent
                radius: w / 2
            }
            Rectangle {
                readonly property real d: look.shapeSpec.aimHandWidth * 4 * look.controller.zoom
                x: -d / 2
                y: hand.lv ? -hand.lv.radius - d / 2 : 0
                width: d; height: d; radius: d / 2
                color: look.colors.accent
            }
        }

        // ---- the hub of the newest pie: what the pie was summoned on, or the
        // aimed slice's name and its line of metadata (rule 1.3) ----
        Rectangle {
            id: hub
            readonly property var lv: look.shown.length > 0 ? look.shown[look.shown.length - 1] : null
            objectName: "hub"
            visible: lv !== null && lv.form !== PieController.List && lv.hubless !== true && !look.drawnElsewhere(lv)
            x: lv ? lv.x - width / 2 : 0
            y: lv ? lv.y - height / 2 : 0
            width: lv ? lv.hubRadius * 2 : 0
            height: width
            radius: width / 2
            color: look.shapeSpec.hub === "ring" ? "transparent" : look.colors.hub
            border.color: look.controller.aimedIndex >= 0 ? look.colors.accent : look.colors.surfaceEdge
            border.width: Math.max(1, look.shapeSpec.edgeWidth) * look.controller.zoom * (look.controller.aimedIndex >= 0 ? 1.5 : 1)
            // Blooms with the pie it belongs to.
            scale: look.hubProgress
            Column {
                id: hubText
                anchors.centerIn: parent
                width: parent.width * 0.8
                property string key: look.controller.hubLabel + "\n" + look.controller.hubDescription
                onKeyChanged: hubFade.restart()
                NumberAnimation { id: hubFade; target: hubText; property: "opacity"; from: 0.25; to: 1; duration: look.ms("hubLabel", "hubLabel"); easing.type: look.easingOf("hubLabel") }
                ThemeIcon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    name: look.controller.hubIcon
                    color: look.colors.hubLabel
                    visible: valid
                    width: hub.width * 0.3; height: width
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    text: look.controller.hubLabel
                    color: look.colors.hubLabel
                    font.bold: true
                    font.pixelSize: Math.max(10, 12 * look.controller.zoom)
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    visible: text.length > 0
                    text: look.controller.hubDescription
                    color: look.colors.labelMuted
                    font.pixelSize: Math.max(9, 10 * look.controller.zoom)
                }
            }
        }
    }
}
