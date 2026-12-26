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
// "petals" (Petal, the second-theme test's theme). Values come from the theme;
// Ember's are the looks spec's (artbook edition 5.13, pp. 27 to 29). The other
// families the format names are drawn as the glass disc (docs/status.md).
//
// Menu format version 2 (tick-tock-pie-engine docs/looks.md): reels and
// controls opened in the pie's place (forms Reel and Control) are drawn by
// tick-tock-controls; the level they replace leaves with the theme's
// controlSlicesOut motion. Flip slices show their state and turn over like a
// card when it changes (rule 2.12).
//
// Sizes the theme gives in pixels are logical pixels at zoom 1; the pie's
// radius, hub radius and slice sectors are always the engine's.

import QtQuick
import QtQuick.Shapes
import org.ticktock.pieengine

Item {
    id: look

    // Screen readers (tick-tock-pie-engine docs/accessibility.md): the pie
    // takes no keyboard focus from its host, so what is aimed is announced
    // as it changes: the aimed slice's name and its line of metadata, or the
    // level's at rest, as the hub reads.
    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Pie menu")
    //
    // Announced once per aim: when what is aimed changes (the level, the
    // slice, Back or the hub), or an action that stayed says why it did not
    // work (tick-tock-pie-engine's actionError; the hub has its words). A live line that changes under it ("56%",
    // "57%") is only described, so a screen reader is not cut off every
    // second (tick-tock-pie-engine's rule, audit PE-08).
    Accessible.description: controller.open ? (controller.hubAccessibleDescription || controller.hubDescription || "") : ""
    Accessible.ignored: unheard
    /// A picture of a pie, not a pie (the Pies settings preview): nothing in
    /// it is offered to assistive technology, whose users get the slice list
    /// instead (audit TH-27: eight disabled menu items were read out).
    property bool inert: false
    /// A rehearsal (pie engine #121): home-search draws its pie once, unseen,
    /// at login, so that the first Meta is as quick as the rest. Drawn as
    /// always, but not offered to assistive technology either: shown and
    /// aimed slices are read out as well as announcements. (Qt reports
    /// `selected` and `focused` of ignored items too, so those stay off.)
    readonly property bool rehearsed: controller.rehearsed === true
    readonly property bool unheard: inert || rehearsed
    readonly property string aimKey: {
        const c = controller;
        return c.open ? [c.levels.length, c.aimedIndex, c.backAimed, c.hubAimed === true, c.hubLabel, c.actionError ?? ""].join("|") : "";
    }
    /// The text of every announcement (for tests), and the last one.
    signal announced(string text)
    property string spokenAim: ""
    /// The aim last announced; a rehearsal's never is.
    property string _spokenKey: ""
    onAimKeyChanged: speakAim()
    function speakAim() {
        const c = controller;
        if (aimKey === "")
            _spokenKey = "";
        if (rehearsed || aimKey === _spokenKey)
            return;
        _spokenKey = aimKey;
        const refusedBefore = _refusedKey !== "";
        _refusedKey = "";
        // Why a slice cannot be used has been read out; that the hub now
        // reads the pie's name again is nothing new.
        if (refusedBefore && c.open && c.aimedIndex < 0 && !c.backAimed && c.hubAimed !== true && !((c.refusedIndex ?? -1) >= 0) && !c.actionError)
            return;
        const name = c.backAimed ? qsTr("Back to %1").arg(c.hubLabel) : c.hubLabel;
        const spoken = c.hubAccessibleDescription || c.hubDescription || "";
        const text = spoken ? name + ", " + spoken : name;
        spokenAim = text;
        Accessible.announce(text);
        announced(text);
    }

    /// A dimmed slice was chosen (PieController.sliceRefused): its rim
    /// flashes once in the label's colour; the accent would say "chosen".
    signal refusedFlashed(int index)
    /// aimKey as it was read out for a refusal; empty otherwise.
    property string _refusedKey: ""
    function showRefused(index) {
        if (_refusedKey === aimKey && !rehearsed && aimKey !== "") { // tried again: heard again
            Accessible.announce(spokenAim);
            announced(spokenAim);
        }
        _refusedKey = aimKey;
        refusedFlashed(index);
    }

    required property PieController controller
    /// The All effects speed from PieView (its effectiveMotionScale): 1
    /// Standard, the half-speed look with the theme's durations as they are;
    /// 0 Off; 2 Slower (tick-tock-pie-engine docs/animation-speed.md).
    property real motionScale: 1
    /// From PieView (tick-tock-pie-engine): true while a host takes the
    /// slices' contents over (the pie-to-search morph). Icons, labels,
    /// chevrons, badges, spinners, the preview pill and list-row text are
    /// hidden, and the hub's icon and texts; the disc, slice borders, rim
    /// and ticks (and the hub's disc and rim) keep drawing.
    property bool slicesContentHidden: false
    /// The pie's per-effect speeds from PieView (`opening`, `closing`,
    /// `aimHighlight`, `hubLabel`, `swap`, `submenu`, `zoom`), each the
    /// person's setting for that effect or All effects. Null: motionScale.
    property QtObject speed: null
    /// A host's own per-effect overrides, which win over `speed`: keys "open",
    /// "close", "aim", "hubLabel", "submenu", "zoom"; values as motionScale.
    property var effectSpeeds: ({})
    /// The theme to draw with. Null or not ready: Ember, the default.
    property Theme theme: null
    /// Sound settings, passed to the feedback player.
    property real feedbackVolume: 1
    property var soundLevels: ({})
    property bool soundMuted: false
    /// Grayscale text: pie surfaces are translucent and composited over
    /// anything, where subpixel (LCD) anti-aliasing shows colour fringes
    /// (live walk LW-34, context pies F-12). Distance-field text also scales
    /// cleanly with zoom. A host may set its own.
    property int textRenderType: Text.QtRendering
    /// A text out of sight keeps the size it had, and takes the one it should
    /// have as it shows. Every slice has a label (under its icon in Ember)
    /// and a badge's count, every level a node's name and a list's header,
    /// mostly hidden; a settled zoom gave each a new size to lay out, and
    /// each new size is a font for fontconfig to find, on the GUI thread and
    /// again on the render thread. On the Dell that was a fifth of the settle
    /// after zooming in (2026-12-17).
    component HeldText: Text {
        /// The size it has while it is seen.
        property real size: 13
        property real _held: 0
        font.pixelSize: visible || _held <= 0 ? size : _held
        onVisibleChanged: _held = !visible && size > 0 ? size : 0
        Component.onCompleted: _held = !visible && size > 0 ? size : 0
    }

    readonly property Theme activeTheme: theme && theme.status === Theme.Ready ? theme : defaultTheme
    readonly property alias sounds: feedback
    /// Version 1 hint: how much the host should blur what is behind the pie, 0 to 1.
    readonly property real backgroundBlur: activeTheme.texture.backgroundBlur ?? 0
    /// How much the host should blur what is behind the pie, logical pixels.
    readonly property real backdropBlur: activeTheme.texture.backdropBlur ?? 0

    readonly property var colors: activeTheme.colors
    readonly property var shapeSpec: activeTheme.shape
    readonly property var textureSpec: activeTheme.texture
    readonly property var anim: activeTheme.animation
    /// The visible outer radius of a level is `radius * outerRadiusFactor`
    /// (same value as ActiveTheme.outerRadiusFactor).
    readonly property real outerRadiusFactor: disc === "glass-disc" ? (shapeSpec.discOuter ?? 1) : 1
    readonly property string disc: shapeSpec.disc === "petals" ? "petals" : "glass-disc"
    readonly property var outline: disc === "petals" ? (shapeSpec.outline ?? null) : null
    /// A petal's size in the outline's specimen units, sampled from its path
    /// (M and C commands): half its length along the slice's direction and
    /// half its width across. A label fits inside the petal, not the wider
    /// sector (Petal's labels ran past their petals at 1x).
    readonly property var petalAxes: {
        if (!outline || !outline.path)
            return null;
        const nums = String(outline.path).match(/-?\d*\.?\d+(?:e-?\d+)?/gi);
        if (!nums || nums.length < 8)
            return null;
        const v = nums.map(Number);
        let x0 = v[0], y0 = v[1];
        let minX = x0, maxX = x0, minY = y0, maxY = y0;
        for (let i = 2; i + 5 < v.length; i += 6) {
            const [x1, y1, x2, y2, x3, y3] = v.slice(i, i + 6);
            for (let k = 1; k <= 16; ++k) {
                const t = k / 16, u = 1 - t;
                const x = u * u * u * x0 + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x3;
                const y = u * u * u * y0 + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y3;
                minX = Math.min(minX, x), maxX = Math.max(maxX, x), minY = Math.min(minY, y), maxY = Math.max(maxY, y);
            }
            x0 = x3, y0 = y3;
        }
        return { half: (maxY - minY) / 2, across: (maxX - minX) / 2 };
    }
    readonly property var labelSpec: shapeSpec.labels ?? null
    /// The theme's faces for its own text (docs/theme-format.md, "fonts";
    /// Ember: Sora SemiBold for the hub's name, Figtree Bold for slice labels,
    /// Figtree Medium for the line under a name), each only where its family
    /// is installed; otherwise null, and the text keeps the system font as
    /// before. The style name picks the face: fonts-sora's weights are wrong.
    readonly property var _installedFamilies: Qt.fontFamilies()
    readonly property string systemFamily: Qt.application.font.family
    readonly property int systemWeight: Qt.application.font.weight
    function themeFace(role) {
        const f = activeTheme.fonts ? activeTheme.fonts[role] : undefined;
        return f && _installedFamilies.indexOf(f.family) >= 0 ? f : null;
    }
    readonly property var hubFace: themeFace("hub")
    readonly property var labelFace: themeFace("label")
    readonly property var detailFace: themeFace("detail")
    readonly property var handArc: shapeSpec.handArc ?? null
    /// The zoom the drawn geometry is built at. During a zoom it stays where
    /// the zoom started: the stage scales the drawn pie about its hub to the
    /// controller's zoom, and the geometry is rebuilt once, when the zoom
    /// settles (zoomSettle). Rebuilding on every notch took 15 to 22 ms of
    /// QML per notch on the Dell, and lagged at 120 Hz (maintainer,
    /// 2026-12-13: "zoom is incredibly laggy").
    property real drawnZoom: 1
    readonly property real zoom: drawnZoom

    Theme { id: defaultTheme; source: "ember" }

    FeedbackSounds {
        id: feedback
        objectName: "feedback"
        category: "pies" // its ticks follow the Pies volume
        theme: look.activeTheme
        volume: look.feedbackVolume
        levels: look.soundLevels
        muted: look.soundMuted
    }

    // ---- timing: the theme's Standard durations times the person's speed ----
    // The look's effects and the pie effect whose speed each follows:
    // "controls" (a flip, the control swap) is tick-tock-controls' effect and
    // follows All effects until it has its own; "hand" follows the pointer
    // directly and has no speed (shell settings list, "How speed works").
    readonly property var speedFactors: ({ open: "opening", close: "closing", aim: "aimHighlight", hubLabel: "hubLabel", submenu: "submenu", zoom: "zoom", swap: "swap" })
    function speedOf(effect) {
        if (effect === "hand")
            return 1;
        if (effect in effectSpeeds)
            return effectSpeeds[effect];
        const factor = speedFactors[effect];
        if (speed && factor && speed[factor] !== undefined)
            return speed[factor];
        return motionScale;
    }
    function has(motion) {
        return !!anim[motion];
    }
    /// A tick with an odd whole-pixel width, exactly vertical or horizontal,
    /// moved onto the middle of a pixel column or row: a 1 px tick at 12, 3,
    /// 6 or 9 o'clock otherwise straddles two pixels at half strength (audit
    /// TH-25). Any other tick is returned as it is.
    function crispTick(p1, p2, width) {
        const w = Math.round(width);
        if (Math.abs(width - w) > 0.05 || w % 2 !== 1)
            return [p1, p2];
        const snap = v => Math.floor(v) + 0.5;
        if (Math.abs(p1.x - p2.x) < 0.01) {
            const x = snap(p1.x);
            return [Qt.point(x, p1.y), Qt.point(x, p2.y)];
        }
        if (Math.abs(p1.y - p2.y) < 0.01) {
            const y = snap(p1.y);
            return [Qt.point(p1.x, y), Qt.point(p2.x, y)];
        }
        return [p1, p2];
    }

    function ms(motion, effect) {
        const m = anim[motion];
        return m ? Math.round(m.duration * speedOf(effect)) : 0;
    }
    function delayOf(motion, effect) {
        const m = anim[motion];
        return m ? Math.round(m.delay * speedOf(effect)) : 0;
    }
    function easingOf(motion) {
        const m = anim[motion];
        return m ? m.easing : Easing.OutCubic;
    }
    /// The BezierSpline control points for easing.bezierCurve (empty otherwise).
    function curveOf(motion) {
        const m = anim[motion];
        return m && m.curve ? m.curve : [];
    }
    function fromOf(motion) {
        const m = anim[motion];
        return m ? m.from : 0;
    }
    function toOf(motion) {
        const m = anim[motion];
        return m ? m.to : 0;
    }
    function opacityFromOf(motion) {
        const m = anim[motion];
        return m ? m.opacityFrom : 1;
    }

    // ---- the icon bubble: the aimed slice's icon, shown larger past the rim
    // when it is drawn small (maintainer, 2026-12-04; "a more liberal range",
    // at the environment's scaling, 2026-12-13; pie engine #120) ----
    /// The bar, at the reference text size: the theme's `shape.minIconSize`
    /// (Ember's is its normal icon; 0 for never). PieView hands it to the
    /// controller when it builds the look; a theme change does so here.
    readonly property real minIconSize: shapeSpec.minIconSize ?? 16
    onMinIconSizeChanged: if (minIconSize > 0 && controller && controller.minIconSize !== undefined) controller.minIconSize = minIconSize
    /// How large things look here against that text size (1 with an engine
    /// older than #120). On-screen sizes: none of these zoom.
    readonly property real perceivedScale: controller.perceivedScale ?? 1
    readonly property real bubbleBar: minIconSize * perceivedScale
    /// The bubble's icon: never below the bar, or it would show an icon
    /// smaller than the one it stands for.
    readonly property real bubbleIcon: Math.max(shapeSpec.previewIconSize ?? 28, minIconSize) * perceivedScale
    /// The margin round that icon, and the bubble's gap past the rim.
    readonly property real bubbleMargin: controller.previewMargin ?? 6
    /// Whether an icon this size at rest gets a bubble. Half a pixel of
    /// rounding is not small.
    function needsBubble(side) { return side < bubbleBar - 0.5; }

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

    /// `lv`, or a copy with no slices when tick-tock-controls draws it. A pie
    /// hidden under a control keeps its slices: Back brings it up again.
    function withoutUnseen(lv) {
        return lv !== null && (lv.form === PieController.Reel || lv.form === PieController.Control) && lv.slices.length > 0 ? Object.assign({}, lv, { slices: [] }) : lv;
    }

    // ---- what is drawn: the controller's levels, kept through the close ----
    property var shown: []
    /// Levels left by Back, folding away: [{lv, index, id}], the id to find
    /// one again: the list gives its delegates copies, so an entry never
    /// equals the one that is done.
    property var folding: []
    property int _folds: 0
    property bool closing: false
    property real closeProgress: 1
    /// One pie swapping for another in place (tick-tock-pie-engine's
    /// CloseReason Swap and swappedIn; motion studies, "Home and context swap
    /// in place"; audit F-04): the slices fold into the hub, or unfold from
    /// it, while the disc and hub stay. 1 is fully out.
    property real swapFold: 1
    property bool _swapping: false
    /// The fold's length: 90 ms at the "swap" speed (PLACEHOLDER base, the
    /// motion studies' figure; a theme has no swap motion yet).
    readonly property int swapMs: Math.round(90 * speedOf("swap"))
    /// For a pie that gives way to one of another program, set by its host:
    /// after the fold the empty disc and the hub stay, for as long as the
    /// host leaves its surface up, so the other pie may be late without a
    /// hole in between. The next pie here starts afresh as ever.
    property bool swapHolds: false
    /// For the pie that takes the place, set by its host before the summon:
    /// when the other one has folded (milliseconds since 1970). Until then
    /// this pie is open and takes its input, but is not seen, or it would
    /// cover the fold on a fast machine. 0, or a time gone by: at once.
    property real swapAt: 0
    /// Open and not seen yet.
    property bool _swapWaiting: false
    property int _swapWait: 0
    property bool _wasOpen: false
    property bool _wasRehearsed: false
    property int _lastAimed: -1
    property int _lastDepth: 0
    /// The stage's scale for a zoom under way: the controller's zoom over
    /// drawnZoom, eased; 1 at rest.
    property real zoomScale: 1
    property real hubProgress: 1
    /// The newest levels while a zoom is under way, drawn when it settles.
    property var _pendingLevels: null
    /// A zoom is under way: drawn scaled, not yet rebuilt.
    readonly property bool zoomSettling: zoomSettle.running || zoomAnim.running
    property bool _selected: false
    /// The aim hand follows the pointer, or swings to a slice stepped to.
    property bool handOnPointer: true
    property point _lastPointer: Qt.point(0, 0)

    /// The chosen slice flashes before the close (selectFlash).
    signal selectFlashed()
    /// For PieView (tick-tock-pie-engine docs/looks.md, "Closing"): the host
    /// keeps the surface up until closeDone(), or at most closeMs: the
    /// selection flash and the close at the current speed.
    readonly property int closeMs: ms("selectFlash", "close") + ms("close", "close")
    signal closeDone()
    /// A control in the pie's place closed back to the pie: the newest level
    /// blooms again (tick-tock-pie-engine docs/looks.md, `restored()`).
    signal rebloom()
    /// The level growing back out of its node after Back in a chain, or
    /// null: the hub and the aim hand wait and grow with it.
    property Item regrowing: null

    // ---- a change of form: a level's form, span and slice angles change
    // while it is open (a zoom step near an edge turns a pie into a fan, and
    // back). Animated (tick-tock-pie-engine docs/looks.md, decided
    // 2026-12-01): every slice keeps its index and swings to its new angle
    // the short way round, with the theme's zoom motion at the zoom speed.
    property var _formFrom: null
    property var _formTarget: []
    property real formProgress: 1
    /// How far a rotating pull has turned a level's ring (pie engine
    /// docs/looks.md, decision 17 refined, 2026-12-10): its angles include
    /// it, and a turn alone is drawn at once, never morphed.
    function turnOf(lv) { return lv ? (lv.rotation || 0) : 0; }
    /// The rotating pull as a transform (pie engine #117, docs/looks.md
    /// "ringTurn"): the slices in `levels` keep their own angles, and the
    /// turned level is drawn with one Rotation about its hub, per frame,
    /// instead of every slice's bindings re-evaluating on each move (the
    /// first pull under Ember took 955 ms of them, 7.2 ms a move). Labels,
    /// icons and pills turn back to stay upright; the hub does not turn.
    readonly property bool turnsRingByTransform: true
    /// Degrees level `i` is turned now (0 for every other level, with
    /// transform mode off, and with an engine older than #117).
    function turnFor(i) { return controller.ringTurnTransform === true && controller.ringTurnLevel === i ? controller.ringTurn : 0; }
    function formKey(lv) {
        // Modulo a turn: the engine keeps spanStart within 0 to 360, so less
        // the turn it may read 360 where it was 0.
        const start = Math.round(((((lv ? lv.spanStart - turnOf(lv) : 0) % 360) + 360) % 360) * 100) % 36000;
        return lv ? [lv.form, start, lv.span.toFixed(2), lv.slices.length].join("|") : "";
    }
    function formChanges(from, to) {
        if (from.length !== to.length)
            return false;
        for (let i = 0; i < to.length; ++i) {
            if (from[i] && to[i] && from[i].slices.length === to[i].slices.length && formKey(from[i]) !== formKey(to[i]))
                return true;
        }
        return false;
    }
    function lerp(a, b, t) { return a + (b - a) * t; }
    function lerpAngle(a, b, t) { return a + ((((b - a) % 360) + 540) % 360 - 180) * t; }
    function blendLevels(from, to, t) {
        return to.map((b, i) => {
            const a = from[i];
            if (!a || !b || a.slices.length !== b.slices.length)
                return b;
            const out = Object.assign({}, b);
            // The swing is of the ring's own angles; the target's turn is
            // drawn as it is.
            const ta = turnOf(a), tb = turnOf(b);
            out.x = lerp(a.x, b.x, t);
            out.y = lerp(a.y, b.y, t);
            out.spanStart = lerpAngle(a.spanStart - ta, b.spanStart - tb, t) + tb;
            out.span = lerp(a.span, b.span, t);
            out.slices = b.slices.map((sb, j) => {
                const sa = a.slices[j];
                return Object.assign({}, sb, { from: lerpAngle(sa.from - ta, sb.from - tb, t) + tb, to: lerpAngle(sa.to - ta, sb.to - tb, t) + tb,
                                               center: lerpAngle(sa.center - ta, sb.center - tb, t) + tb });
            });
            return out;
        });
    }
    /// True while new levels (and, after a zoom, a new zoom) are being put
    /// in. One change reaches a slice through a dozen properties in turn, and
    /// each turn used to fit its icon and label again: 7 and 9 times per
    /// slice for one settled zoom. The costly bindings hold their last value
    /// meanwhile (`held`) and run once, when this turns false.
    property bool _building: false
    function build(change) {
        const outer = _building;
        _building = true;
        try {
            change();
        } finally {
            _building = outer;
        }
    }
    function showLevels(levels) { build(() => _showLevels(levels)); }
    function _showLevels(levels) {
        _formTarget = levels;
        if (_wasOpen && formChanges(shown, levels) && ms("zoom", "zoom") > 0) {
            const from = shown; // as drawn now, mid-swing included
            formAnim.stop();
            _formFrom = from;
            formProgress = 0;
            shown = _formFrom;
            formAnim.start();
        } else if (_formFrom !== null && formAnim.running) {
            shown = blendLevels(_formFrom, _formTarget, formProgress);
        } else {
            _formFrom = null;
            shown = levels;
        }
    }
    onFormProgressChanged: {
        if (_formFrom !== null && formAnim.running)
            shown = blendLevels(_formFrom, _formTarget, formProgress);
    }
    NumberAnimation {
        id: formAnim
        target: look; property: "formProgress"; from: 0; to: 1
        duration: look.ms("zoom", "zoom")
        easing.type: look.easingOf("zoom")
        easing.bezierCurve: look.curveOf("zoom")
        // finished() also comes from stop(): only a swing that ran out lands.
        onFinished: {
            if (look.formProgress >= 1 && look._formFrom !== null) {
                look._formFrom = null;
                look.shown = look._formTarget;
            }
        }
    }

    /// The zoom the ring round a control is drawn at while the control eases
    /// to a new one: the control's zoom as it draws itself now, set by
    /// whoever draws the control (tick-tock-controls' layer, or the host), so
    /// the ring and the control move as one. 0 (the default) follows the
    /// controller: each notch's size at once.
    property real controlRingZoom: 0
    /// And where its centre is then, a point in the coordinates of
    /// `controlCenter`: near a screen's edge a growing control also moves in.
    /// Undefined (the default) follows the controller.
    property var controlRingCenter: undefined
    /// The tick ring goes round the control that is open, whatever its kind:
    /// set by whoever draws it, for a reel opened from within another control
    /// (the music control's players). A reel in the pie's place has it anyway.
    property bool controlRingShown: false
    /// The open control draws the tick ring round itself, as one object with
    /// the rest of it (tick-tock-controls' reel, 2026-12-22): the look draws
    /// none round it, and the ring folds, fades and glides with the control.
    /// While MorphRing has the ring (ringDrawn) the control draws none.
    property bool controlDrawsRing: false
    /// The newest level and the zoom as the controller has them (until the
    /// closed pie is gone), read once per change in sync(). Reading `controller.levels` converts every item
    /// of every level, over 200 in the Apps reel: nothing else here reads it.
    /// One value, so its parts never disagree: { level, zoom }, or null.
    property var _live: null

    function sync() {
        // A copy, not the property: on Qt 6.8 a list read from a property
        // stays a live reference to it, so `shown` would change with the
        // controller and a change of form would never be seen as one.
        const levels = Array.from(controller.levels, lv => Object.assign({}, lv));
        if (levels.length > 0)
            _live = { level: levels[levels.length - 1], zoom: controller.zoom };
        if (controller.open) {
            // One sound per change: a level that opened or went back is
            // heard as that, not also as a tick (audit TH-13).
            let levelSound = false;
            // A real pie in place of a rehearsal still open is a fresh one:
            // it blooms, sounds and is announced, even with the same aim.
            const afterRehearsal = _wasOpen && _wasRehearsed && !rehearsed;
            _wasRehearsed = rehearsed;
            if (afterRehearsal)
                Qt.callLater(speakAim);
            if (!_wasOpen || afterRehearsal) {
                levelSound = true;
                closeAnim.stop();
                swapOutAnim.stop();
                _swapping = false;
                closing = false;
                closeProgress = 1;
                _selected = false;
                formAnim.stop();
                _formFrom = null;
                shown = []; // a fresh pie: every level blooms again
                endMorph();
                _control = null;
                folding = [];
                _lastAimed = -1;
                _lastDepth = 0;
                zoomAnim.stop();
                zoomSettle.stop();
                _pendingLevels = null;
                drawnZoom = controller.zoom;
                zoomScale = 1;
                if (controller.swappedIn === true) {
                    // In another pie's place: the disc and hub are there.
                    hubBloom.stop();
                    hubProgress = 1;
                    swapFold = 0;
                    _swapWait = Math.max(0, Math.min(1000, swapAt - Date.now()));
                    _swapWaiting = _swapWait > 0;
                    swapInAnim.restart();
                } else {
                    swapInAnim.stop();
                    _swapWaiting = false;
                    swapFold = 1;
                    hubBloom.restart();
                }
                swapAt = 0;
                feedback.play("open");
            } else if (levels.length > _lastDepth) {
                levelSound = true;
                feedback.play("submenu");
            } else if (levels.length < _lastDepth) {
                levelSound = true;
                feedback.play("back");
                if (has("submenuFold")) {
                    const left = [];
                    for (let i = levels.length; i < shown.length; ++i) {
                        if (!drawnElsewhere(shown[i]))
                            left.push({ lv: shown[i], index: i, id: ++_folds });
                    }
                    folding = folding.concat(left);
                }
            }
            // A zoom: the drawn pie scales to the controller's zoom, and the
            // levels wait until it settles. A change of levels' number or
            // form, or a level drawn elsewhere, does not wait.
            const zooming = controller.zoom !== drawnZoom && drawnZoom > 0 && !levelSound && sameShape(levels, shown);
            if (zooming) {
                zoomAnim.stop();
                zoomAnim.to = controller.zoom / drawnZoom;
                zoomAnim.restart();
                zoomSettle.restart();
            }
            const pointer = controller.pointer;
            const aimed = controller.aimedIndex;
            if (pointer.x !== _lastPointer.x || pointer.y !== _lastPointer.y)
                handOnPointer = true;
            else if (aimed !== _lastAimed)
                handOnPointer = false;
            _lastPointer = pointer;
            // A tick at each aim crossing, with the rim flash; a dimmed slice
            // gives none (rule 2.28).
            if (aimed >= 0 && !levelSound && aimed !== _lastAimed
                    && levels[levels.length - 1]?.slices?.find(s => s.index === aimed)?.enabled !== false)
                feedback.tick();
            _lastAimed = aimed;
            _lastDepth = levels.length;
            if (zooming || (_pendingLevels !== null && zoomSettle.running && sameShape(levels, shown))) {
                _pendingLevels = levels;
            } else {
                settleZoom(levels);
            }
            _wasOpen = true;
        } else if (_wasOpen) {
            _wasOpen = false;
            zoomSettle.stop();
            _pendingLevels = null;
            formAnim.stop();
            _formFrom = null;
            if (shown.length > 0) {
                closing = true;
                // After this event: a selection's activated() comes with the
                // same change, and decides whether the chosen slice flashes first.
                Qt.callLater(look.startClose);
            }
        }
    }
    /// Whether two sets of levels differ only in size and aim: the same
    /// number of levels, each the same form with as many slices.
    function sameShape(a, b) {
        if (!a || !b || a.length !== b.length)
            return false;
        for (let i = 0; i < a.length; ++i) {
            if (a[i].form !== b[i].form || a[i].slices.length !== b[i].slices.length)
                return false;
        }
        return true;
    }
    /// Draws `levels` at the controller's zoom: the one rebuild a zoom
    /// costs, with the stage's scale back to 1 in the same step.
    function settleZoom(levels) {
        zoomSettle.stop();
        _pendingLevels = null;
        build(() => {
            if (drawnZoom !== controller.zoom) {
                zoomAnim.stop();
                drawnZoom = controller.zoom;
                zoomScale = 1;
            }
            showLevels(levels);
        });
    }
    function keepOpen() {
        if (controller.open)
            _selected = false;
    }
    function startClose() {
        if (!closing || closeAnim.running || swapOutAnim.running)
            return;
        if (_swapping)
            swapOutAnim.restart();
        else
            closeAnim.restart();
    }
    function foldDone(id) {
        folding = folding.filter(f => f.id !== id);
    }

    // ---- the morph to a control (approved by the maintainer, 2026-12-16;
    // tick-tock-pie-engine docs/looks.md, "The morph to a control"): the pie
    // gathers into one ring, holds until the control is there and gives way to
    // it; Back plays it the other way. MorphRing draws the pie meanwhile, moved
    // by the render thread alone, since making the control keeps the GUI
    // thread busy; the slices' own icons slide in, moved by animators too.
    // Where the ring cannot be drawn (petals, a hollow ring, no shaders) or
    // effects are off, the pie waits as it is and cross-fades.
    /// The pie in the middle of it, or null: { level, from, slice, to, ring,
    /// at, back }: its index and level, the chosen slice, the control's place,
    /// whether MorphRing draws it, when it started, and whether it is Back's.
    property var _morph: null
    /// The control open now and the pie it came from, for the way back: as _morph.
    property var _control: null
    readonly property bool morphing: _morph !== null
    readonly property bool ringDrawn: _morph !== null && _morph.ring
    /// MorphRing is on screen now. It goes when its last motion ends, a turn
    /// before the engine settles the morph (ringDrawn): a control that draws
    /// its own ring (controlDrawsRing) takes it over from this, in one frame.
    readonly property bool morphRingShown: morphRing.visible
    /// How much of a held pie the cross-fade has left.
    property real holdFade: 1
    /// The cross-fade's length: the motion study's, at any speed, since it is
    /// what reduced motion gets.
    readonly property int crossFadeMs: 120
    /// The slices' icons go in, come back out (over ms, from `share` of the way
    /// in), or are put back at once.
    signal gathering(int ms)
    signal scattering(int wait, int ms, real share)
    /// From the pie's place to the control's: a pie at a screen's edge glides
    /// there. MorphRing's centre is this times growth() (shaders/morph.glsl):
    /// 0.3645 of it by the end of the gather, in-cubic; on Back the icons come
    /// in at 0.757 of it and follow out-quart, which is that curve there.
    readonly property point glide: _morph !== null ? Qt.point(_morph.to.x - _morph.from.x, _morph.to.y - _morph.from.y) : Qt.point(0, 0)
    readonly property real glideIn: 0.3645
    readonly property real glideBack: 0.757
    signal morphOver()
    function morphMs(key, standard) { return has(key) ? ms(key, "controls") : Math.round(standard * speedOf("controls")); }
    function controlPlace() {
        const c = controller;
        return { x: c.controlCenter.x, y: c.controlCenter.y, radius: c.controlRadius, hubRadius: c.controlHubRadius };
    }
    function ringFits(from, slice) {
        return speedOf("controls") > 0 && disc === "glass-disc" && morphRing.usable && slice !== undefined && from.hollow !== true
            && (from.form === PieController.Full || from.form === PieController.EdgeFan || from.form === PieController.CornerFan)
            && from.slices.length <= morphRing.most;
    }
    function startMorph() {
        endMorph();
        const level = shown.length - 2;
        if (level < 0)
            return;
        // As it was: the engine calls the pie under a control hidden.
        const from = Object.assign({}, shown[level], { hidden: false }), slice = from.slices.find(s => s.chosen === true);
        _control = { level: level, from: from, slice: slice, to: controlPlace(), ring: ringFits(from, slice), at: Date.now(), back: false,
                     stays: shown[level + 1].form === PieController.Reel };
        holdFade = 1;
        _morph = _control;
        if (ringDrawn) {
            morphRing.amber = 1;
            morphRing.gather();
            gathering(morphRing.gatherMs);
        }
    }
    /// The control is there: give way to it.
    function leaveMorph() {
        if (_morph === null || _morph.back)
            return;
        if (ringDrawn) {
            morphRing.amber = 0; // its MorphPiece has the chosen slice now
            morphRing.become();
            hubLeaves.start();
            glideOn.start();
        } else {
            crossFade.from = holdFade;
            crossFade.to = 0;
            crossFade.restart();
        }
    }
    /// Over, wherever it was: the pie is drawn as it is, or not at all.
    function endMorph() {
        if (_morph === null)
            return;
        crossFade.stop();
        hubLeaves.stop();
        morphRing.stop();
        _morph = null;
        morphOver();
        holdFade = 1;
    }
    /// Back: the control becomes the pie again.
    function returnToPie() {
        const was = _control, early = _morph !== null && !_morph.back;
        const level = shown.length - 1, from = level >= 0 ? shown[level] : null;
        _control = null;
        if (was === null || from === null || was.level !== level || from.slices.length !== was.from.slices.length) {
            endMorph();
            rebloom();
            return;
        }
        const gone = early && morphRing.amber === 0;
        endMorph();
        const slice = from.slices.find(s => s.aimed === true) ?? from.slices.find(s => s.index === was.slice?.index);
        _morph = { level: level, from: from, slice: slice, to: was.to, ring: was.ring && ringFits(from, slice), at: Date.now(), back: true, stays: was.stays };
        if (ringDrawn && early && !gone) {
            const come = Math.min(Date.now() - was.at, morphRing.gatherMs);
            morphRing.undo(come);
            scattering(0, Math.max(1, come), come / morphRing.gatherMs);
        } else if (ringDrawn) {
            morphRing.giveBack();
            scattering(morphRing.returnMs / 2, morphRing.returnMs / 2, 1);
        } else {
            holdFade = early ? 1 : 0;
            crossFade.from = holdFade;
            crossFade.to = 1;
            crossFade.restart();
        }
    }
    NumberAnimation {
        id: crossFade
        target: look; property: "holdFade"; duration: look.crossFadeMs
        onFinished: look.endMorph()
    }
    Connections {
        target: look.controller
        ignoreUnknownSignals: true // an engine before controlState: no morph; before sliceRefused: no sign
        function onSliceRefused(index) { look.showRefused(index); }
        function onControlStateChanged() {
            switch (look.controller.controlState) {
            case PieController.Waiting: look.startMorph(); break;
            case PieController.Ready: look.leaveMorph(); break;
            case PieController.Settled: look.endMorph(); break;
            default: // closed for good; after Back, restored() follows
                if (!look.controller.open) {
                    look.endMorph();
                    look._control = null;
                }
            }
        }
        function onControlGeometryChanged() {
            if (look._control !== null && look.controller.controlRadius > 0)
                look._control.to = look.controlPlace(); // where the way back starts
        }
    }

    Connections {
        target: look.controller
        function onChanged() { look.sync(); }
        function onRestored() { look.returnToPie(); }
        function onActivated(path, actionType, actionArgs) {
            feedback.play("select");
            if (look.has("selectFlash")) {
                look._selected = true;
                look.selectFlashed();
                // An action that stays leaves the pie open: no close follows.
                Qt.callLater(look.keepOpen);
            }
        }
        function onToggled(path, checked, binding, actionType, actionArgs) {
            feedback.play(checked || !("flipOff" in look.activeTheme.sounds) ? "flip" : "flipOff");
        }
        function onClosed(reason) {
            if (reason === PieController.Cancelled)
                feedback.play("cancel");
            // PieController.Swap is undefined on an engine without it.
            look._swapping = PieController.Swap !== undefined && reason === PieController.Swap;
            look._swapWaiting = false;
        }
    }
    Component.onCompleted: sync()

    SequentialAnimation {
        id: closeAnim
        // The chosen slice flashes, then the pie closes (looks spec, selectFlash).
        PauseAnimation { duration: look._selected ? look.ms("selectFlash", "close") : 0 }
        NumberAnimation {
            target: look; property: "closeProgress"; from: 1; to: 0
            duration: look.ms("close", "close")
            easing.type: look.easingOf("close")
            easing.bezierCurve: look.curveOf("close")
        }
        onFinished: { look.closing = false; look.shown = []; look.folding = []; look._live = null; look.closeProgress = 1; look._selected = false; look.closeDone(); }
        onStopped: if (look.closeProgress <= 0) { look.closing = false; look.shown = []; look.folding = []; look._live = null; look.closeProgress = 1; }
    }
    NumberAnimation {
        id: swapOutAnim
        target: look; property: "swapFold"; from: 1; to: 0
        duration: look.swapMs
        easing.type: Easing.InCubic
        onFinished: {
            look.closing = false;
            look._swapping = false;
            look.folding = [];
            if (!look.swapHolds) {
                look.shown = [];
                look._live = null;
                look.swapFold = 1;
            }
            look.closeDone();
        }
    }
    SequentialAnimation {
        id: swapInAnim
        PauseAnimation { duration: look._swapWait }
        PropertyAction { target: look; property: "_swapWaiting"; value: false }
        NumberAnimation {
            target: look; property: "swapFold"; from: 0; to: 1
            duration: look.swapMs
            easing.type: Easing.OutCubic
        }
    }
    NumberAnimation {
        id: hubBloom
        target: look; property: "hubProgress"; from: 0; to: 1
        duration: look.ms("open", "open")
        easing.type: look.easingOf("open")
        easing.bezierCurve: look.curveOf("open")
    }
    NumberAnimation {
        id: zoomAnim
        target: look; property: "zoomScale"; to: 1
        duration: look.ms("zoom", "zoom")
        easing.type: look.easingOf("zoom")
        easing.bezierCurve: look.curveOf("zoom")
    }
    // A zoom has settled once its ease has run and no notch came for a
    // moment: then the levels are drawn at the new zoom, once.
    Timer {
        id: zoomSettle
        interval: look.ms("zoom", "zoom") + 120
        onTriggered: {
            if (zoomAnim.running) {
                restart();
                return;
            }
            if (look._pendingLevels !== null)
                look.settleZoom(look._pendingLevels);
        }
    }

    // One level of the pie, for the shown levels and for those folding away.
    Component {
        id: levelDelegate

        Item {
            id: level
            required property int index
            required property var modelData
            /// A level left by Back, folding away.
            readonly property bool ghost: typeof modelData === "object" && modelData !== null
            readonly property int levelIndex: ghost ? modelData.index : index
            /// The level drawn here. Of one that tick-tock-controls draws (a
            /// reel, a control) without its slices: nothing here shows them,
            /// and the Apps reel's 233 cost half a second as it opened, their
            /// hidden items most of it, every walk over them the rest.
            readonly property var lv: ghost ? modelData.lv : look.withoutUnseen(look.shown[index] ?? null)
            readonly property bool isList: lv !== null && lv.form === PieController.List
            // A pie under a control is no node of the chain: it keeps its slices,
            // for the morph and for Back.
            readonly property bool asNode: !ghost && lv !== null && !lv.newest && lv.hidden !== true && look.controller.mode === PieController.NodeChain
            /// MorphRing draws this level's glass now; only its icons are drawn here.
            readonly property bool gathered: !ghost && look.ringDrawn && look._morph.level === levelIndex
            readonly property bool firstLevel: levelIndex === 0
            readonly property int sliceCount: lv ? lv.slices.length : 0
            readonly property bool elsewhere: !ghost && look.drawnElsewhere(lv)
            /// A child ring drawn as a short arc outside its slice (engine
            /// form Arc, PieController.Arc; plates p. 20 and desktop-1).
            readonly property bool isArc: lv !== null && lv.form === 6
            /// The outermost level carries the disc's rim and ticks: every pie
            /// of a chain, and the newest of concentric rings; an arc carries
            /// none, so the pie it hangs on keeps them.
            readonly property bool outerFrame: look.controller.mode === PieController.NodeChain || ghost
                || (lv !== null && !isArc && (lv.newest || (look.shown[levelIndex + 1] ?? null)?.form === 6))
            readonly property real cx: lv ? lv.x : 0
            readonly property real cy: lv ? lv.y : 0
            readonly property real radiusR: lv ? lv.radius : 0
            readonly property real discR: radiusR * (outerFrame ? (look.shapeSpec.discOuter ?? 1) : 1)
            // A fan under a host widget (the clock, lv.anchorRadius) with an
            // inner radius of 0 fills from the apex: the widget covers it.
            readonly property real sliceR0: !lv || ((lv.anchorRadius ?? 0) > 0 && lv.innerRadius <= 0) ? 0
                : lv.innerRadius + (look.shapeSpec.sliceInset ?? 0) * look.zoom
            readonly property real discR0: lv && (firstLevel || look.controller.mode === PieController.NodeChain) && lv.hubless !== true ? 0 : (lv ? lv.innerRadius : 0)
            readonly property real a0: lv ? lv.spanStart : 0
            readonly property real sweep: lv ? lv.span : 360
            /// A rotating pull's turn of this ring, drawn by `transform` below.
            readonly property real ringTurn: ghost ? 0 : look.turnFor(levelIndex)
            transform: [
                Rotation { origin.x: level.cx; origin.y: level.cy; angle: level.ringTurn },
                Translate { x: level.slideX; y: level.slideY }
            ]
            // A submenu opens where it was clicked, inside this pie, so this
            // pie's node makes room beside it (tick-tock-pie-engine, the
            // maintainer, 2026-12-18): the level's place is its node's while
            // it is one. It slides there, and grows back out of it on its way
            // home, instead of jumping.
            property point slideFrom: Qt.point(0, 0)
            property point _was: Qt.point(0, 0)
            property bool _wasNode: false
            property int _depth: 0
            property real slideIn: 0
            readonly property real slide: fromNode ? 1 - progress : slideIn
            readonly property real slideX: slide > 0 ? (slideFrom.x - cx) * slide : 0
            readonly property real slideY: slide > 0 ? (slideFrom.y - cy) * slide : 0
            onLvChanged: {
                if (ghost || lv === null || lv.form === PieController.List)
                    return;
                const node = !lv.newest && lv.hidden !== true && look.controller.mode === PieController.NodeChain;
                // Also as the chain grows or shrinks past it: every node makes
                // room for the newest pie. Not for a zoom, which moves them all.
                if (node !== _wasNode || (node && _depth !== look.shown.length)) {
                    slideFrom = Qt.point(_was.x + slideX, _was.y + slideY);
                    if (node) {
                        slideAnim.duration = look.ms("submenu", "submenu");
                        slideAnim.restart();
                    } else {
                        slideAnim.stop();
                        slideIn = 0;
                    }
                    _wasNode = node;
                }
                _depth = look.shown.length;
                _was = Qt.point(lv.x, lv.y);
            }
            NumberAnimation {
                id: slideAnim
                target: level; property: "slideIn"; from: 1; to: 0
                easing.type: Easing.OutCubic
            }

            /// 0 to 1: this level's opening (the pie's, a submenu's, a regrow), or
            /// its fold when it is a ghost.
            property real progress: ghost ? 1 : 0
            /// The motion this level opens (or folds) with.
            property string motionKey: ghost ? "submenuFold" : (firstLevel ? "open" : (look.controller.mode === PieController.ChildRing && look.has("childRing") ? "childRing" : "submenu"))
            readonly property real fromScale: fromNode ? nodeScale : look.fromOf(motionKey)
            /// Back in a chain (the maintainer, 2026-12-17): the pie comes out
            /// of its node, from the node's size, not from a shrunk pie.
            property bool fromNode: false
            readonly property real nodeScale: lv && lv.radius > 0 ? Math.min(1, (lv.nodeRadius ?? 0) / lv.radius) : 0
            /// Back in a chain, during the regrow's delay: still drawn as its node.
            property bool waitingToRegrow: false
            /// Drawn as a node: one, or one about to grow back out.
            readonly property bool shownAsNode: asNode || waitingToRegrow
            /// Growing back out of its node: the node cross-fades to the pie
            /// over the regrow's first crossFadeMs (the maintainer,
            /// 2026-12-17: "Cross-fade the node"). 1: all node, 0: all pie.
            property real nodeFade: 0
            readonly property real pieFade: 1 - nodeFade
            /// PLACEHOLDER: the maintainer's "about 80 ms" of the 280 ms
            /// regrow, at the submenu speed; the looks spec has no value yet.
            readonly property int crossFadeMs: Math.round(80 * look.speedOf("submenu"))
            readonly property real fromOpacity: look.opacityFromOf(motionKey)
            readonly property real growScale: fromScale + (1 - fromScale) * progress
            /// 1 while the level is here; a level replaced by a control leaves.
            property real presence: 1

            anchors.fill: parent
            objectName: ghost ? "folding-" + levelIndex : "level-" + index
            // A level is a popup menu named after the item that opened it;
            // parent nodes, levels folding away and levels drawn by
            // tick-tock-controls are not read out.
            Accessible.role: Accessible.PopupMenu
            Accessible.name: lv ? (lv.label ?? "") : ""
            Accessible.description: lv ? (lv.accessibleDescription ?? lv.description ?? "") : ""
            Accessible.ignored: look.unheard || ghost || asNode || elsewhere
            visible: lv !== null && presence > 0.001
            opacity: presence * (!ghost && look._morph !== null && look._morph.level === levelIndex ? look.holdFade : 1)

            function speedKey() { return firstLevel ? "open" : "submenu"; }
            Component.onCompleted: {
                presence = elsewhere ? 0 : 1;
                if (ghost) {
                    foldAnim.start();
                } else if (firstLevel && look.controller.swappedIn === true) {
                    progress = 1; // no bloom: the slices unfold from the hub (swapFold)
                } else {
                    openAnim.duration = look.ms(motionKey, speedKey());
                    openAnim.start();
                }
            }
            NumberAnimation {
                id: openAnim
                target: level; property: "progress"; from: 0; to: 1
                easing.type: look.easingOf(level.motionKey)
                easing.bezierCurve: look.curveOf(level.motionKey)
            }
            SequentialAnimation {
                id: foldAnim
                NumberAnimation {
                    target: level; property: "progress"; from: 1; to: 0
                    duration: look.ms("submenuFold", "submenu")
                    easing.type: look.easingOf("submenuFold")
                    easing.bezierCurve: look.curveOf("submenuFold")
                }
                // Not at once: with effects off the fold is over as it starts,
                // while the list is still making this very delegate.
                ScriptAction { script: Qt.callLater(look.foldDone, level.modelData.id) }
            }
            // Back in a chain: the parent grows back from its node.
            // It stays its node through the delay, then blooms out of it.
            onAsNodeChanged: {
                if (asNode) {
                    // Into a submenu again before it had grown back.
                    regrowAnim.stop();
                    waitingToRegrow = false;
                    fromNode = false;
                    nodeFade = 0;
                    progress = 1;
                    if (look.regrowing === level)
                        look.regrowing = null;
                } else if (!ghost && look.has("submenuRegrow")) {
                    motionKey = "submenuRegrow";
                    fromNode = true;
                    progress = 0;
                    nodeFade = 1;
                    waitingToRegrow = true;
                    look.regrowing = level;
                    regrowAnim.restart();
                }
            }
            Component.onDestruction: if (look.regrowing === level) look.regrowing = null
            SequentialAnimation {
                id: regrowAnim
                PauseAnimation { duration: look.delayOf("submenuRegrow", "submenu") }
                ScriptAction { script: level.waitingToRegrow = false }
                ParallelAnimation {
                    NumberAnimation {
                        target: level; property: "progress"; to: 1
                        duration: look.ms("submenuRegrow", "submenu")
                        easing.type: look.easingOf("submenuRegrow")
                        easing.bezierCurve: look.curveOf("submenuRegrow")
                    }
                    NumberAnimation { target: level; property: "nodeFade"; to: 0; duration: level.crossFadeMs }
                }
                ScriptAction { script: if (look.regrowing === level) look.regrowing = null }
            }
            // Back from a control in the pie's place: the newest level grows
            // back as the parent does after Back in a chain (looks spec,
            // effects.submenuBloom: parentRegrowDelayMs, parentRegrowMs).
            Connections {
                target: look
                function onRebloom() {
                    if (level.ghost || !level.lv || !level.lv.newest || !look.has("submenuRegrow"))
                        return;
                    presenceAnim.stop();
                    level.presence = 1;
                    level.fromNode = false;
                    level.waitingToRegrow = false;
                    level.nodeFade = 0;
                    level.motionKey = "submenuRegrow";
                    level.progress = 0;
                    regrowAnim.restart();
                }
            }
            // A control in the pie's place: the slices go, and come back after.
            onElsewhereChanged: {
                presenceAnim.stop();
                // The morph has the pie: it stays until that is over.
                if (elsewhere ? look.controller.controlState === PieController.Waiting : look._control !== null) {
                    presence = 1;
                    return;
                }
                presenceAnim.to = elsewhere ? 0 : 1;
                presenceAnim.duration = look.ms("controlSlicesOut", "controls");
                presenceAnim.start();
            }
            Connections {
                target: look
                function onMorphOver() {
                    if (!level.ghost && !presenceAnim.running)
                        level.presence = level.elsewhere ? 0 : 1;
                }
            }
            NumberAnimation {
                id: presenceAnim
                target: level; property: "presence"
                easing.type: look.easingOf("controlSlicesOut")
                easing.bezierCurve: look.curveOf("controlSlicesOut")
            }

            /// Where one slice is in its own opening, 0 to 1.
            function rank(i) {
                // Clockwise from 12 o'clock (looks spec, Petal's opening).
                if (!lv)
                    return i;
                const c = lv.slices[i].center;
                let r = 0;
                for (const s of lv.slices) {
                    if (s.center < c)
                        ++r;
                }
                return r;
            }
            readonly property var motion: look.anim[motionKey] ?? null
            readonly property bool staggered: motion !== null && motion.stagger > 0 && motion.duration > 0 && !ghost
            function sliceProgress(i) {
                if (staggered) {
                    const each = motion.each > 0 ? motion.each : motion.duration;
                    return Math.max(0, Math.min(1, (progress * motion.duration - rank(i) * motion.stagger) / each));
                }
                if (look.anim.openStyle !== "unfold" || sliceCount < 2)
                    return progress;
                // Version 1 unfold: one after another, clockwise.
                const stagger = 0.5 / sliceCount;
                return Math.max(0, Math.min(1, (progress - i * stagger) / (1 - (sliceCount - 1) * stagger)));
            }

            // ---- a parent node of a chain (artbook p. 19) ----
            Rectangle {
                antialiasing: true
                visible: (level.shownAsNode || level.nodeFade > 0) && !level.isList
                opacity: level.asNode ? 1 : level.nodeFade
                x: level.cx - width / 2
                y: level.cy - height / 2
                width: level.lv ? level.lv.nodeRadius * 2 : 0
                height: width
                radius: width / 2
                // The plate: surface at 88 %, a hairline of the label at 25 %
                // (white in Ember; dark on a light theme, audit TH-23).
                color: Qt.alpha(look.colors.surface, 0.88)
                border.color: Qt.alpha(look.colors.label, 0.25)
                border.width: Math.max(1, 1.5 * look.zoom)
                id: node
                objectName: "node-" + level.levelIndex
                // The level's icon, else its letter; its name below; a dot on
                // the side the chain went (mode-node plate).
                readonly property var went: level.lv ? level.lv.slices.find(s => s.chosen === true) ?? null : null
                ThemeIcon {
                    id: nodeIcon
                    anchors.centerIn: parent
                    width: parent.width * 0.5
                    height: width
                    // The house only for the home pie; any other parent shows
                    // its own icon, else its letter (live walk LW-09).
                    name: level.lv ? (level.lv.icon || (level.levelIndex === 0 && look.controller.home === true ? "tt-home" : "")) : ""
                    // The app the level stands for, where the menu says
                    // (appId, tick-tock-pie-engine#129): finds the theme's
                    // icon for an app whose icon name says nothing.
                    app: level.lv?.appId ?? ""
                    color: look.colors.hubLabel
                }
                HeldText {
                    renderType: look.textRenderType
                    anchors.centerIn: parent
                    visible: !nodeIcon.valid
                    text: level.lv && level.lv.label ? level.lv.label.charAt(0) : ""
                    color: look.colors.hubLabel
                    font.bold: true
                    size: Math.max(9, parent.width * 0.25)
                }
                HeldText {
                    objectName: "nodeName-" + level.levelIndex
                    // On the side the engine keeps clear of the chain's links
                    // (nodeLabelAngle, nodeLabelX/Y; tick-tock-pie-engine#87,
                    // live walk LW-08): its near edge at that point, kept on
                    // screen. Without them, below the node.
                    readonly property bool placed: level.lv && level.lv.nodeLabelX !== undefined
                    readonly property real angle: placed ? level.lv.nodeLabelAngle ?? 180 : 180
                    readonly property real alignX: angle > 30 && angle < 150 ? 0 : (angle > 210 && angle < 330 ? 1 : 0.5)
                    readonly property real alignY: angle >= 330 || angle <= 30 ? 1 : (angle >= 150 && angle <= 210 ? 0 : 0.5)
                    readonly property real atX: placed ? level.lv.nodeLabelX : parent.x + parent.width / 2
                    readonly property real atY: placed ? level.lv.nodeLabelY : parent.y + parent.height * 1.12
                    x: Math.round(Math.max(0, Math.min(look.width - width, atX - width * alignX))) - parent.x
                    y: Math.round(Math.max(0, Math.min(look.height - height, atY - height * alignY))) - parent.y
                    // A hollow ring's content (a launcher, a thumbnail) carries
                    // its own name: no second one over it (live walk LW-49).
                    visible: !(level.lv && level.lv.hollow === true)
                    renderType: look.textRenderType
                    text: level.lv ? (level.lv.label ?? "") : ""
                    color: look.colors.label
                    size: Math.max(9, parent.width * 0.225)
                }
                // Eight dots round the node (artbook mode-node plate: at
                // 0.75 of the node's radius, radius 0.0875 of it, white at
                // 45 %); the one nearest the way the chain went is the
                // accent and larger (0.15).
                Repeater {
                    model: 8
                    delegate: Rectangle {
                        required property int index
                        readonly property real at: index * 45
                        readonly property bool on: node.went !== null
                            && Math.abs(((at - node.went.center + 540) % 360) - 180) <= 22.5
                        antialiasing: true
                        width: node.width * (on ? 0.15 : 0.0875)
                        height: width
                        radius: width / 2
                        color: on ? look.colors.accent : Qt.alpha(look.colors.label, 0.45)
                        x: node.width / 2 + Math.sin(at * Math.PI / 180) * node.width * 0.375 - width / 2
                        y: node.height / 2 - Math.cos(at * Math.PI / 180) * node.width * 0.375 - height / 2
                    }
                }
            }

            // ---- the shadow under the disc (Ember) ----
            Shape {
                id: shadowShape
                readonly property var spec: look.shapeSpec.shadow ?? null
                readonly property real r: spec ? (spec.size + spec.blur) * level.radiusR : 0
                readonly property real sy: spec ? level.cy + spec.offsetY * level.radiusR : 0
                visible: spec !== null && look.disc === "glass-disc" && !level.isList && !level.shownAsNode && !level.gathered && level.outerFrame && level.sweep >= 360 && level.lv !== null
                anchors.fill: parent
                opacity: (level.fromOpacity + (1 - level.fromOpacity) * level.progress) * level.pieFade
                preferredRendererType: Shape.CurveRenderer
                transform: Scale { origin.x: level.cx; origin.y: level.cy; xScale: level.growScale; yScale: xScale }
                ShapePath {
                    strokeColor: "transparent"
                    fillGradient: RadialGradient {
                        centerX: level.cx; centerY: shadowShape.sy; centerRadius: shadowShape.r
                        focalX: level.cx; focalY: shadowShape.sy; focalRadius: 0
                        GradientStop { position: 0; color: look.colors.shadow }
                        GradientStop {
                            position: shadowShape.spec ? Math.max(0, (shadowShape.spec.size - shadowShape.spec.blur) / (shadowShape.spec.size + shadowShape.spec.blur)) : 0
                            color: look.colors.shadow
                        }
                        GradientStop { position: 1; color: Qt.alpha(look.colors.shadow, 0) }
                    }
                    PathAngleArc { centerX: level.cx; centerY: shadowShape.sy; radiusX: shadowShape.r; radiusY: shadowShape.r; startAngle: 0; sweepAngle: 360; moveToStart: true }
                }
            }

            // ---- the glass disc behind a level's slices (Ember) ----
            Shape {
                id: discShape
                visible: look.disc === "glass-disc" && !level.isList && !level.shownAsNode && !level.gathered && level.lv !== null
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                opacity: (level.fromOpacity + (1 - level.fromOpacity) * level.progress) * look.textureSpec.opacity * level.pieFade
                transform: Scale { origin.x: level.cx; origin.y: level.cy; xScale: level.growScale; yScale: xScale }
                readonly property real cx: level.cx
                readonly property real cy: level.cy
                readonly property real r0: level.discR0
                readonly property real r1: level.discR
                readonly property real a0: level.a0
                readonly property real sweep: level.sweep
                // A fan's disc goes along the outer arc, in to the inner arc's
                // start, and back along it. The explicit line matters when the
                // inner radius is 0 (a fan with a hub): Qt drops an arc of
                // radius 0, and the path then closed along the outer arc's
                // chord, which only passes through the center for a half fan
                // (a corner's quarter fan drew a triangle, Dell, 2026-11-30).
                // A whole ring has two separate circles: the line goes nowhere.
                readonly property real innerAngle: (a0 - 90 + sweep) * Math.PI / 180
                readonly property real innerX: sweep >= 360 ? cx + r1 * Math.cos(innerAngle) : cx + r0 * Math.cos(innerAngle)
                readonly property real innerY: sweep >= 360 ? cy + r1 * Math.sin(innerAngle) : cy + r0 * Math.sin(innerAngle)
                // The disc.
                ShapePath {
                    fillColor: look.colors.surface
                    strokeColor: "transparent"
                    fillRule: ShapePath.OddEvenFill
                    PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r1; radiusY: discShape.r1; startAngle: discShape.a0 - 90; sweepAngle: discShape.sweep; moveToStart: true }
                    PathLine { x: discShape.innerX; y: discShape.innerY }
                    PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r0; radiusY: discShape.r0; startAngle: discShape.a0 - 90 + discShape.sweep; sweepAngle: -discShape.sweep; moveToStart: discShape.sweep >= 360 }
                }
                // Sheen: light falling across the glass (none in Ember).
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
                    PathLine { x: discShape.innerX; y: discShape.innerY }
                    PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r0; radiusY: discShape.r0; startAngle: discShape.a0 - 90 + discShape.sweep; sweepAngle: -discShape.sweep; moveToStart: discShape.sweep >= 360 }
                }
            }
            // Rim and ticks, drawn at full strength over the translucent disc.
            Shape {
                id: rimShape
                visible: discShape.visible
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                opacity: (level.fromOpacity + (1 - level.fromOpacity) * level.progress) * level.pieFade
                transform: Scale { origin.x: level.cx; origin.y: level.cy; xScale: level.growScale; yScale: xScale }
                readonly property var ticks: look.shapeSpec.ticks ?? null
                readonly property bool bandTicks: ticks !== null && ticks.band !== undefined
                objectName: "rim-" + level.levelIndex
                /// The ticks' and lines' last paths, kept while `look._building`.
                readonly property var held: ({ minor: [], boundary: [], lines: [] })
                /// Version 2: the boundary ticks' angles, one per slice edge.
                readonly property var boundaryAngles: {
                    const t = ticks;
                    if (!t || !t.boundary || !level.lv || !level.outerFrame || level.sliceCount < 1)
                        return [];
                    const angles = level.lv.slices.map(s => s.from);
                    if (discShape.sweep < 360)
                        angles.push(level.lv.slices[level.sliceCount - 1].to);
                    else if (level.sliceCount < 2)
                        return [];
                    return angles;
                }
                /// The minor ticks' angles: the clock's, within the sweep, none
                /// within half a step of a boundary tick (live walk LW-07: a
                /// dim tick 3 px beside every bright one).
                readonly property var minorAngles: {
                    const t = ticks;
                    if (!t || t.count <= 0 || !level.lv || (bandTicks && !level.outerFrame))
                        return [];
                    const step = 360 / t.count;
                    const bounds = bandTicks ? boundaryAngles : [];
                    const out = [];
                    for (let i = 0; i < t.count; ++i) {
                        const a = i * step + look.turnOf(level.lv); // the ticks turn with the ring
                        const rel = ((a - discShape.a0) % 360 + 360) % 360;
                        if (discShape.sweep < 360 && rel > discShape.sweep)
                            continue;
                        if (bounds.some(b => Math.abs((((a - b) % 360) + 540) % 360 - 180) < step / 2 - 1e-6))
                            continue;
                        out.push(a);
                    }
                    return out;
                }
                // Rim.
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: look.colors.surfaceEdge
                    strokeWidth: look.shapeSpec.edgeWidth * look.zoom
                    PathAngleArc { centerX: discShape.cx; centerY: discShape.cy; radiusX: discShape.r1; radiusY: discShape.r1; startAngle: discShape.a0 - 90; sweepAngle: discShape.sweep; moveToStart: true }
                }
                // Clock ticks (rule 1.17): version 2 in a band outside the
                // slices; version 1 inside the rim.
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: rimShape.bandTicks ? look.colors.tickMinor : look.colors.tick
                    strokeWidth: (rimShape.ticks ? rimShape.ticks.width : 1) * look.zoom
                    capStyle: rimShape.bandTicks ? ShapePath.RoundCap : ShapePath.FlatCap
                    PathMultiline {
                        paths: look._building ? rimShape.held.minor : (rimShape.held.minor = minorPaths())
                        function minorPaths() {
                            const t = rimShape.ticks;
                            if (!t || t.count <= 0 || !level.lv || (rimShape.bandTicks && !level.outerFrame))
                                return [];
                            const out = [];
                            const R = level.radiusR;
                            const band = discShape.r1 - Math.max(level.lv.innerRadius, level.lv.anchorRadius ?? 0);
                            for (const a of rimShape.minorAngles) {
                                let ri, ro;
                                if (rimShape.bandTicks) {
                                    ri = R + t.band.from * look.zoom;
                                    ro = R + t.band.to * look.zoom;
                                } else {
                                    const major = t.majorEvery > 0 && Math.round((a - look.turnOf(level.lv)) * t.count / 360) % t.majorEvery === 0;
                                    const len = band * t.length * (major ? 2 : 1);
                                    ro = discShape.r1 - band * 0.06;
                                    ri = ro - len;
                                }
                                out.push(look.crispTick(Qt.point(look.px(discShape.cx, ro, a), look.py(discShape.cy, ro, a)),
                                                        Qt.point(look.px(discShape.cx, ri, a), look.py(discShape.cy, ri, a)),
                                                        (t.width ?? 1) * look.zoom));
                            }
                            return out;
                        }
                    }
                }
                // Version 2: a longer tick on every boundary between slices.
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: look.colors.tick
                    strokeWidth: (rimShape.ticks && rimShape.ticks.boundary ? rimShape.ticks.boundary.width : 0) * look.zoom
                    capStyle: ShapePath.RoundCap
                    PathMultiline {
                        paths: look._building ? rimShape.held.boundary : (rimShape.held.boundary = boundaryPaths())
                        function boundaryPaths() {
                            const t = rimShape.ticks;
                            if (!t || !t.boundary || !level.lv || !level.outerFrame || level.sliceCount < 1)
                                return [];
                            const R = level.radiusR;
                            const ri = R + t.boundary.from * look.zoom, ro = R + t.boundary.to * look.zoom;
                            return rimShape.boundaryAngles.map(a => [Qt.point(look.px(discShape.cx, ri, a), look.py(discShape.cy, ri, a)),
                                                    Qt.point(look.px(discShape.cx, ro, a), look.py(discShape.cy, ro, a))]);
                        }
                    }
                }
                // Version 1: lines between the slices.
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: look.colors.fillEdge.a > 0 || (look.shapeSpec.sliceGap ?? 0) > 0 ? "transparent" : look.colors.surfaceEdge
                    strokeWidth: Math.max(1, look.shapeSpec.edgeWidth) * look.zoom
                    PathMultiline {
                        paths: look._building ? rimShape.held.lines : (rimShape.held.lines = linePaths())
                        function linePaths() {
                            if (!level.lv || level.sliceCount < 2)
                                return [];
                            const out = [];
                            for (const s of level.lv.slices) {
                                if (discShape.sweep < 360 && s.from <= discShape.a0 + 0.01)
                                    continue; // a fan's first edge is the rim's end
                                out.push([Qt.point(look.px(discShape.cx, level.sliceR0, s.from), look.py(discShape.cy, level.sliceR0, s.from)),
                                          Qt.point(look.px(discShape.cx, level.radiusR, s.from), look.py(discShape.cy, level.radiusR, s.from))]);
                            }
                            return out;
                        }
                    }
                }
            }

            // ---- slices ----
            /// Whether any icon drawn here gets a bubble when aimed (a hubless
            /// fan's name plate then makes room for it).
            readonly property bool bubbles: {
                if (shownAsNode)
                    return false;
                for (let i = 0; i < sliceRepeater.count; ++i) {
                    if (sliceRepeater.itemAt(i)?.smallIcon === true)
                        return true;
                }
                return false;
            }
            Repeater {
                id: sliceRepeater
                // Kept while the level is a node, hidden: Back finds them
                // ready, with nothing to make again (round 33).
                model: level.isList ? 0 : level.sliceCount
                delegate: Item {
                    id: slice
                    required property int index
                    readonly property var s: level.lv.slices[index]
                    readonly property var lv: level.lv
                    /// Its icon is below the bubble's bar at rest.
                    readonly property bool smallIcon: icon.valid && look.needsBubble(mark.restSide)
                    readonly property real p: level.sliceProgress(index)
                    readonly property bool petals: look.disc === "petals"
                    readonly property bool outlined: petals && look.outline !== null
                    readonly property real r0: level.sliceR0
                    readonly property real r1: lv.radius
                    // Petals without an outline (version 1): a rounded sector,
                    // inset by the gap and the corner radius. Glass: the gap.
                    readonly property real corner: petals ? look.shapeSpec.cornerRadius * look.zoom : 0
                    readonly property real gapPx: petals ? r1 * look.shapeSpec.sliceGap * Math.PI / 180 : 0
                    readonly property real inset: corner + gapPx / 2
                    readonly property bool split: level.sliceCount > 1 || lv.span < 360
                    readonly property real gapDeg: !petals && split ? (look.shapeSpec.sliceGap ?? 0) / 2 : 0
                    // Never 0: Qt drops an arc of radius 0, and the outline then
                    // closes along the outer arc's chord.
                    readonly property real ri: Math.max(0.01, r0 + (petals ? inset : 0))
                    readonly property real ro: r1 - (petals ? corner : 0)
                    readonly property real ai0: s.from + gapDeg + (split ? look.insetDeg(inset, ro) : 0)
                    readonly property real ai1: s.to - gapDeg - (split ? look.insetDeg(inset, ro) : 0)
                    readonly property real aj0: s.from + gapDeg + (split ? look.insetDeg(inset, ri) : 0)
                    readonly property real aj1: s.to - gapDeg - (split ? look.insetDeg(inset, ri) : 0)
                    readonly property bool whole: level.sliceCount === 1 && lv.span >= 360
                    readonly property bool isFlip: s.flip === true
                    readonly property bool danger: s.control === "pull"
                    readonly property color restColor: {
                        const fills = look.colors.fills;
                        // Aimed, it stays red, stronger: never the accent.
                        if (danger)
                            return s.aimed ? Qt.alpha(look.colors.danger, 0.35) : look.colors.danger;
                        if (fills && fills.length > 0)
                            return fills[index % fills.length];
                        return petals ? look.colors.surface : look.colors.fill;
                    }
                    // The chosen one's stays the accent's all through the morph: so does its slice.
                    readonly property color labelColor: fill > 0.5 || glow > 0.5 || markMover.chosenOne ? look.colors.accentLabel : (danger ? look.colors.dangerLabel : look.colors.label)

                    // A flip slice shows its state; aiming only outlines it.
                    // It turns over like a card when the state changes (rule 2.12).
                    property bool shownChecked: s.checked === true
                    property real turn: 0
                    readonly property bool checkedNow: s.checked === true
                    onCheckedNowChanged: {
                        if (!isFlip || !look.has("flip") || look.ms("flip", "controls") <= 0) {
                            shownChecked = checkedNow;
                            return;
                        }
                        turnAnim.restart();
                    }
                    SequentialAnimation {
                        id: turnAnim
                        NumberAnimation { target: slice; property: "turn"; from: 0; to: 0.5; duration: look.ms("flip", "controls") / 2; easing.type: Easing.InSine }
                        ScriptAction { script: slice.shownChecked = slice.checkedNow }
                        NumberAnimation { target: slice; property: "turn"; from: 0.5; to: 1; duration: look.ms("flip", "controls") / 2; easing.type: Easing.OutSine }
                        PropertyAction { target: slice; property: "turn"; value: 0 }
                    }
                    /// Chosen, and its action under way with the pie still open: pressed.
                    readonly property bool pending: s.pending === true
                    property real fill: isFlip ? (shownChecked ? 1 : 0) : danger ? 0 : (s.aimed || pending || (s.chosen && look._morph !== null && look._morph.level === level.levelIndex) ? 1 : (s.chosen ? 0.35 : 0))
                    property real flash: 0
                    /// The sign that this dimmed slice was chosen in vain.
                    property real refusal: 0
                    /// The select flash on the chosen slice.
                    property real glow: 0
                    readonly property bool petalAimed: outlined && s.aimed && !isFlip
                    property real petalGrow: petalAimed ? look.shapeSpec.aimedScale ?? 1 : 1
                    Behavior on petalGrow { NumberAnimation { duration: slice.s.aimed ? look.ms("aimFill", "aim") : look.ms("aimDrain", "aim") } }

                    anchors.fill: parent
                    objectName: level.ghost ? "folding-slice-" + index : "slice-" + level.levelIndex + "-" + index
                    // A menu item (the Back slice: a button), selected and
                    // focused while aimed, disabled while dimmed (rule 2.30).
                    Accessible.role: s.back === true ? Accessible.Button : Accessible.MenuItem
                    Accessible.name: s.back === true ? qsTr("Back to %1").arg(s.label) : (s.label ?? "")
                    Accessible.description: {
                        const said = s.accessibleDescription ?? s.description ?? "";
                        return s.badge ? (said ? said + ", " + s.badge : s.badge) : said;
                    }
                    // A gap (an empty slot that keeps every direction): nothing
                    // is drawn or read.
                    Accessible.ignored: look.unheard || s.gap === true || level.asNode
                    visible: s.gap !== true && !level.shownAsNode
                    Accessible.checkable: s.flip === true
                    Accessible.checked: s.flip === true && s.checked === true
                    Accessible.selected: s.aimed === true && !look.unheard
                    Accessible.focused: s.aimed === true && !look.unheard
                    enabled: s.enabled !== false
                    // Dimmed in place (rule 2.30).
                    opacity: (s.enabled ? 1 : (look.shapeSpec.dimmedOpacity ?? 0.35)) * (level.fromOpacity + (1 - level.fromOpacity) * p) * look.swapFold * level.pieFade
                    // A petal's parts overlap: while translucent, blend them as one.
                    layer.enabled: petals && opacity < 1
                    layer.samples: 4
                    layer.smooth: true

                    Behavior on fill {
                        enabled: !slice.isFlip
                        NumberAnimation {
                            duration: slice.s.aimed ? look.ms("aimFill", "aim") : look.ms("aimDrain", "aim")
                            easing.type: slice.s.aimed ? look.easingOf("aimFill") : look.easingOf("aimDrain")
                            easing.bezierCurve: slice.s.aimed ? look.curveOf("aimFill") : look.curveOf("aimDrain")
                        }
                    }
                    readonly property bool aimed: s.aimed
                    onAimedChanged: if (aimed) flashAnim.restart()
                    // The visual partner of the aim sound: the rim flashes on each crossing.
                    SequentialAnimation {
                        id: flashAnim
                        PropertyAction { target: slice; property: "flash"; value: 1 }
                        NumberAnimation { target: slice; property: "flash"; to: 0; duration: look.ms("rimFlash", "aim"); easing.type: look.easingOf("rimFlash"); easing.bezierCurve: look.curveOf("rimFlash") }
                    }
                    // With effects off the sign stands as long, without a fade.
                    SequentialAnimation {
                        id: refusalAnim
                        PropertyAction { target: slice; property: "refusal"; value: 1 }
                        PauseAnimation { duration: look.ms("rimFlash", "aim") > 0 ? 0 : look.anim.rimFlash?.duration ?? 320 }
                        NumberAnimation { target: slice; property: "refusal"; to: 0; duration: look.ms("rimFlash", "aim"); easing.type: look.easingOf("rimFlash"); easing.bezierCurve: look.curveOf("rimFlash") }
                    }
                    Connections {
                        target: look
                        function onRefusedFlashed(index) {
                            if (slice.s.index === index && !level.ghost && level.lv && level.lv.newest)
                                refusalAnim.restart();
                        }
                        function onSelectFlashed() {
                            if (slice.s.aimed && level.lv && level.lv.newest)
                                glowAnim.restart();
                        }
                    }
                    SequentialAnimation {
                        id: glowAnim
                        PropertyAction { target: slice; property: "glow"; value: 1 }
                        NumberAnimation { target: slice; property: "glow"; to: 0; duration: look.ms("selectFlash", "close"); easing.type: look.easingOf("selectFlash"); easing.bezierCurve: look.curveOf("selectFlash") }
                    }

                    // ---- where the slice's mark sits; petals: the petal's center ----
                    readonly property real kOutline: outlined ? lv.radius / look.outline.specimen : 1
                    // What can be seen of the band: past the widget at the apex.
                    readonly property real clearR: Math.max(r0, lv.anchorRadius ?? 0)
                    readonly property real restDistance: outlined ? look.outline.center * kOutline : (clearR + r1) / 2
                    readonly property var openMotion: level.motion
                    readonly property real startDistance: openMotion && openMotion.fromDistance >= 0 ? openMotion.fromDistance * look.zoom : restDistance
                    readonly property real distance: level.staggered ? startDistance + (restDistance - startDistance) * p : restDistance
                    readonly property real ownScale: level.staggered ? level.fromScale + (1 - level.fromScale) * p : 1
                    readonly property real markX: look.px(lv.x, distance, s.center)
                    readonly property real markY: look.py(lv.y, distance, s.center)

                    transform: [
                        Rotation {
                            origin.x: slice.lv.x; origin.y: slice.lv.y
                            angle: look.anim.openStyle === "unfold" && !level.staggered ? -(1 - slice.p) * (slice.s.to - slice.s.from) : 0
                        },
                        Scale {
                            origin.x: slice.lv.x; origin.y: slice.lv.y
                            // A swap folds the slices into the hub's size.
                            readonly property real hubFraction: slice.lv.radius > 0 ? Math.min(1, (slice.lv.hubRadius ?? 0) / slice.lv.radius) : 0
                            xScale: (level.staggered ? 1 : level.fromScale + (1 - level.fromScale) * slice.p) * (hubFraction + (1 - hubFraction) * look.swapFold)
                            yScale: xScale
                        },
                        // The flip turn: about the slice's center line.
                        Rotation {
                            origin.x: slice.markX; origin.y: slice.markY
                            axis { x: Math.sin(slice.s.center * Math.PI / 180); y: -Math.cos(slice.s.center * Math.PI / 180); z: 0 }
                            angle: slice.turn < 0.5 ? slice.turn * 180 : (slice.turn - 1) * 180
                        }
                    ]

                    // A petal drawn from the theme's outline (Petal, looks spec).
                    Repeater {
                        model: slice.outlined ? [false, true] : []
                        delegate: Shape {
                            id: petalShape
                            required property bool modelData
                            readonly property bool accentLayer: modelData
                            readonly property real k: slice.kOutline * slice.ownScale * slice.petalGrow
                            anchors.fill: parent
                            opacity: accentLayer ? Math.max(slice.fill, slice.glow) : 1
                            visible: opacity > 0
                            preferredRendererType: Shape.CurveRenderer
                            transform: [
                                Scale { xScale: petalShape.k; yScale: petalShape.k },
                                Rotation { angle: slice.s.center },
                                Translate { x: slice.markX; y: slice.markY }
                            ]
                            ShapePath {
                                fillColor: petalShape.accentLayer ? (slice.glow > slice.fill ? look.colors.flash : look.colors.accent) : slice.restColor
                                strokeColor: petalShape.accentLayer ? "transparent" : look.colors.surfaceEdge
                                strokeWidth: petalShape.k > 0 ? look.shapeSpec.edgeWidth * look.zoom / petalShape.k : 0
                                PathSvg { path: look.outline ? look.outline.path : "" }
                            }
                        }
                    }
                    // A petal without an outline (version 1): a rounded, separate sector.
                    Shape {
                        visible: slice.petals && !slice.outlined
                        anchors.fill: parent
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            fillColor: slice.restColor
                            strokeColor: slice.corner > 0 ? slice.restColor : "transparent"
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
                        strength: (look.textureSpec.grain ?? 0) * (1 - slice.fill)
                        outline: slice.outlined ? look.outline.path : ""
                        outlineX: slice.markX; outlineY: slice.markY
                        outlineAngle: slice.s.center
                        outlineScale: slice.kOutline * slice.ownScale * slice.petalGrow
                        centerX: slice.lv.x; centerY: slice.lv.y
                        outerRadius: slice.ro; innerRadius: slice.ri
                        outerFrom: slice.ai0; outerTo: slice.ai1
                        innerFrom: slice.aj0; innerTo: slice.aj1
                        cornerRadius: slice.corner
                    }
                    // Glass: the slice at rest (fill and outline), then the
                    // aimed or chosen fill in the accent, then the select flash.
                    Repeater {
                        model: slice.outlined ? [] : (slice.petals ? [1, 2] : [0, 1, 2])
                        delegate: Shape {
                            id: layerShape
                            required property int modelData
                            readonly property int layerKind: modelData // 0 rest, 1 accent, 2 flash
                            anchors.fill: parent
                            readonly property real strength: layerKind === 0 ? 1 : layerKind === 1 ? slice.fill * (slice.s.aimed && look.activeTheme.formatVersion < 2 ? 0.92 : 1) : slice.glow
                            // Under MorphRing it is see-through, not invisible: a
                            // Shape that was is built again as it shows, a frame
                            // late, and the pie would blink as the ring goes.
                            opacity: level.gathered ? 0 : strength
                            visible: strength > 0
                            // Fill and rounding stroke overlap: blend them as one.
                            layer.enabled: slice.corner > 0 && opacity < 1
                            layer.samples: 4
                            layer.smooth: true
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                readonly property color tone: layerShape.layerKind === 0 ? slice.restColor : layerShape.layerKind === 1 ? look.colors.accent : look.colors.flash
                                fillColor: tone
                                strokeColor: slice.corner > 0 ? tone : (layerShape.layerKind === 0 ? look.colors.fillEdge : "transparent")
                                strokeWidth: slice.corner > 0 ? slice.corner * 2 : look.zoom
                                joinStyle: slice.corner > 0 ? ShapePath.RoundJoin : ShapePath.MiterJoin
                                capStyle: ShapePath.RoundCap
                                fillRule: ShapePath.OddEvenFill
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.ro; radiusY: slice.ro; startAngle: slice.ai0 - 90; sweepAngle: slice.ai1 - slice.ai0; moveToStart: true }
                                PathAngleArc { centerX: slice.lv.x; centerY: slice.lv.y; radiusX: slice.ri; radiusY: slice.ri; startAngle: slice.aj1 - 90; sweepAngle: slice.aj0 - slice.aj1; moveToStart: slice.whole }
                                PathLine { x: look.px(slice.lv.x, slice.ro, slice.ai0); y: look.py(slice.lv.y, slice.ro, slice.ai0) }
                            }
                        }
                    }
                    // Rim flash: a band outside the rim (version 2) or a line.
                    Shape {
                        id: flashShape
                        readonly property var band: look.shapeSpec.flashBand ?? null
                        anchors.fill: parent
                        opacity: slice.isFlip && slice.s.aimed ? 1 : slice.flash
                        visible: opacity > 0 && !slice.outlined && !level.gathered
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            fillColor: flashShape.band ? look.colors.accent : "transparent"
                            strokeColor: flashShape.band ? "transparent" : look.colors.accent
                            strokeWidth: 3 * look.zoom
                            capStyle: ShapePath.RoundCap
                            fillRule: ShapePath.OddEvenFill
                            PathAngleArc {
                                centerX: slice.lv.x; centerY: slice.lv.y
                                radiusX: slice.r1 + (flashShape.band ? flashShape.band.to : 3) * look.zoom; radiusY: radiusX
                                startAngle: slice.ai0 - 90; sweepAngle: slice.ai1 - slice.ai0; moveToStart: true
                            }
                            PathAngleArc {
                                centerX: slice.lv.x; centerY: slice.lv.y
                                radiusX: flashShape.band ? slice.r1 + flashShape.band.from * look.zoom : slice.r1 + 3 * look.zoom; radiusY: radiusX
                                startAngle: slice.ai1 - 90; sweepAngle: flashShape.band ? slice.ai0 - slice.ai1 : 0; moveToStart: !flashShape.band
                            }
                        }
                    }
                    // The refusal's flash: where the rim flash is, or round the
                    // petal. Beside the slice, not in it: a dimmed slice is
                    // drawn at a third of its strength. Made only when needed.
                    Loader {
                        parent: slice.parent
                        anchors.fill: parent
                        z: 1
                        active: slice.refusal > 0 && !level.gathered
                        sourceComponent: Shape {
                            id: refusalShape
                            objectName: "refusal-" + level.levelIndex + "-" + slice.index
                            readonly property var band: slice.outlined ? null : look.shapeSpec.flashBand ?? null
                            readonly property real k: slice.outlined ? slice.kOutline * slice.ownScale : 1
                            opacity: 0.8 * slice.refusal * look.swapFold // the study's strength
                            preferredRendererType: Shape.CurveRenderer
                            transform: [
                                Scale { xScale: refusalShape.k; yScale: refusalShape.k },
                                Rotation { angle: slice.outlined ? slice.s.center : 0 },
                                Translate { x: slice.outlined ? slice.markX : 0; y: slice.outlined ? slice.markY : 0 }
                            ]
                            ShapePath {
                                fillColor: refusalShape.band ? look.colors.label : "transparent"
                                strokeColor: refusalShape.band ? "transparent" : look.colors.label
                                strokeWidth: refusalShape.k > 0 ? 3 * look.zoom / refusalShape.k : 0
                                capStyle: ShapePath.RoundCap
                                PathSvg { path: refusalShape.path }
                            }
                            readonly property string path: {
                                if (slice.outlined)
                                    return look.outline ? look.outline.path : "";
                                const z = look.zoom, cx = slice.lv.x, cy = slice.lv.y, b = refusalShape.band;
                                const outer = slice.r1 + (b ? b.to : 3) * z, inner = slice.r1 + (b ? b.from : 3) * z;
                                const large = Math.abs(slice.ai1 - slice.ai0) > 180 ? 1 : 0;
                                const at = (r, a) => look.px(cx, r, a) + " " + look.py(cy, r, a);
                                const arc = "M " + at(outer, slice.ai0) + " A " + outer + " " + outer + " 0 " + large + " 1 " + at(outer, slice.ai1);
                                return b ? arc + " L " + at(inner, slice.ai1) + " A " + inner + " " + inner + " 0 " + large + " 0 " + at(inner, slice.ai0) + " Z" : arc;
                            }
                        }
                    }
                    // A petal's flip state is outlined in the accent when aimed.
                    Shape {
                        id: flipOutline
                        visible: slice.outlined && slice.isFlip && slice.s.aimed
                        anchors.fill: parent
                        preferredRendererType: Shape.CurveRenderer
                        readonly property real k: slice.kOutline * slice.ownScale
                        transform: [
                            Scale { xScale: flipOutline.k; yScale: flipOutline.k },
                            Rotation { angle: slice.s.center },
                            Translate { x: slice.markX; y: slice.markY }
                        ]
                        ShapePath {
                            fillColor: "transparent"
                            strokeColor: look.colors.accent
                            strokeWidth: flipOutline.k > 0 ? 3 * look.zoom / flipOutline.k : 0
                            PathSvg { path: look.outline ? look.outline.path : "" }
                        }
                    }

                    // Icon first (rule 1.13), the label as the fallback (1.14).
                    // An icon is never captioned: the hub names the aimed slice (rule 1.3).
                    // A short count ("3", "99+") as a small accent pill on the
                    // rim (nt-history plate).
                    Rectangle {
                        antialiasing: true
                        objectName: "badge"
                        rotation: -level.ringTurn // upright while the ring turns
                        visible: !look.slicesContentHidden && !level.gathered && (slice.s.badge ?? "") !== ""
                        readonly property real along: slice.s.center + Math.min(14, Math.abs(slice.s.to - slice.s.from) / 4)
                        z: 2
                        width: Math.max(height, count.implicitWidth + 8 * look.zoom)
                        height: 16 * look.zoom
                        radius: height / 2
                        color: look.colors.accent
                        x: look.px(slice.lv.x, slice.r1 - height / 2, along) - width / 2
                        y: look.py(slice.lv.y, slice.r1 - height / 2, along) - height / 2
                        HeldText {
                            renderType: look.textRenderType
                            id: count
                            anchors.centerIn: parent
                            text: slice.s.badge ?? ""
                            color: look.colors.accentLabel
                            font.bold: true
                            size: Math.max(8, 10 * look.zoom)
                        }
                    }
                    // The aimed slice's icon, too small to make out where it
                    // is: a copy in a pill just outside the rim, in the style
                    // of the hubless fan's name pill (maintainer, 2026-12-04).
                    // In a hollow ring the pill has the slice's name too (the
                    // maintainer, 2026-12-18: "names beside the slices"; its
                    // hub's text is on a plate below the ring, up to 400 px
                    // from the slice): the plate names the target until a
                    // slice is aimed. Other pies have their hub in reach.
                    Rectangle {
                        antialiasing: true
                        objectName: "preview"
                        rotation: -level.ringTurn // upright while the ring turns
                        // On-screen pixels, whatever the pie's zoom.
                        readonly property real iconSide: look.bubbleIcon
                        readonly property bool named: slice.lv.hollow === true && (slice.s.label ?? "").length > 0
                        readonly property bool hasIcon: !named || ((slice.s.icon ?? "").length > 0 && bubbleMark.valid)
                        readonly property bool wanted: !look.slicesContentHidden && !level.gathered && look._control === null && slice.s.aimed === true && (slice.smallIcon || named) && !mark.busy
                        readonly property real sinAt: Math.sin(slice.s.center * Math.PI / 180)
                        readonly property real cosAt: Math.cos(slice.s.center * Math.PI / 180)
                        /// From the pie's middle to the pill's, past the rim.
                        readonly property real at: level.discR + look.bubbleMargin + height / 2
                        /// The pill's near end stays at the slice: a name runs
                        /// outward, to the side the slice is on.
                        readonly property real outward: (width - height) / 2 * Math.max(-1, Math.min(1, sinAt * 1.6))
                        readonly property real outX: look.px(slice.lv.x, at, slice.s.center) + outward - width / 2
                        readonly property real outY: look.py(slice.lv.y, at, slice.s.center) - height / 2
                        /// No room outside (a ring at the top of the screen): a
                        /// named pill goes inside the ring, at its top or foot.
                        readonly property bool inside: named && (outY < 0 || outY + height > look.height)
                        readonly property real inAt: {
                            const room = Math.max(0, slice.lv.innerRadius - look.bubbleMargin);
                            return Math.max(0, Math.sqrt(Math.max(0, room * room - width * width / 4)) - height / 2);
                        }
                        width: named ? pillRow.implicitWidth + 2 * look.bubbleMargin + 12 * look.perceivedScale : height
                        height: iconSide + 2 * look.bubbleMargin
                        radius: height / 2
                        z: 3
                        // Kept on screen.
                        x: Math.max(0, Math.min(look.width - width, inside ? slice.lv.x - width / 2 : outX))
                        y: Math.max(0, Math.min(look.height - height, inside ? slice.lv.y + (outY < 0 ? -inAt : inAt) - height / 2 : outY))
                        // The theme's surface, as the plate (audit TH-23).
                        color: Qt.alpha(look.colors.surface, 0.9)
                        border.color: Qt.alpha(look.colors.accent, 0.6)
                        border.width: 1.5
                        opacity: wanted ? 1 : 0
                        visible: opacity > 0
                        Behavior on opacity {
                            NumberAnimation { duration: slice.s.aimed ? look.ms("aimFill", "aim") : look.ms("aimDrain", "aim") }
                        }
                        Row {
                            id: pillRow
                            anchors.centerIn: parent
                            spacing: 8 * look.perceivedScale
                            ThemeIcon {
                                id: bubbleMark
                                anchors.verticalCenter: parent.verticalCenter
                                visible: parent.parent.hasIcon
                                width: parent.parent.iconSide; height: width
                                name: slice.s.icon
                                app: slice.s.appId ?? ""
                                color: look.colors.label
                            }
                            Column {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: parent.parent.named
                                Text {
                                    objectName: "previewName"
                                    renderType: look.textRenderType
                                    text: slice.s.label ?? ""
                                    color: look.colors.label
                                    font.pixelSize: 17 * look.perceivedScale
                                    font.family: look.labelFace ? look.labelFace.family : look.systemFamily
                                    font.styleName: look.labelFace ? look.labelFace.style : ""
                                    font.weight: look.labelFace ? look.labelFace.weight : 650
                                    textFormat: Text.PlainText
                                }
                                Text {
                                    objectName: "previewLine"
                                    renderType: look.textRenderType
                                    visible: text.length > 0
                                    text: slice.s.aimed === true ? look.controller.hubDescription : ""
                                    color: Qt.alpha(look.colors.label, 0.7)
                                    font.pixelSize: 12 * look.perceivedScale
                                    font.family: look.detailFace ? look.detailFace.family : look.systemFamily
                                    font.styleName: look.detailFace ? look.detailFace.style : ""
                                    font.weight: look.detailFace ? look.detailFace.weight : look.systemWeight
                                    textFormat: Text.PlainText
                                }
                            }
                        }
                    }
                    // The morph slides the mark toward the hub: these two items
                    // are moved by animators only, on the render thread.
                    Item {
                        id: markMover
                        readonly property bool chosenOne: level.gathered && look._morph.slice !== undefined && look._morph.slice.index === slice.s.index
                        /// From its place to just outside the hub, or into it.
                        readonly property point inward: {
                            const r = 12 * look.zoom + (slice.lv.hubRadius ?? 0);
                            return chosenOne ? Qt.point(slice.lv.x - slice.markX, slice.lv.y - 0.3 * slice.lv.hubRadius - slice.markY)
                                             : Qt.point(look.px(slice.lv.x, r, slice.s.center) - slice.markX, look.py(slice.lv.y, r, slice.s.center) - slice.markY);
                        }
                        readonly property real small: chosenOne ? 0.92 : 0.58
                        /// Puts it `share` of the way in (0: in its place), the
                        /// pie `glided` of the way to the control.
                        function place(share, glided) {
                            markIn.stop();
                            markOut.stop();
                            const e = share < 0.5 ? 4 * share ** 3 : 1 - (2 - 2 * share) ** 3 / 2; // in-out cubic
                            x = inward.x * e + look.glide.x * glided;
                            y = inward.y * e + look.glide.y * glided;
                            markShrink.scale = 1 + (small - 1) * e;
                            markShrink.opacity = Math.max(0, 1 - share / 0.85);
                        }
                        Connections {
                            target: look
                            enabled: !level.ghost
                            function onGathering(ms) {
                                if (!level.gathered)
                                    return;
                                markMover.place(0, 0);
                                markIn.ms = ms;
                                markIn.start();
                            }
                            function onScattering(wait, ms, share) {
                                if (!level.gathered)
                                    return;
                                markMover.place(share, wait > 0 ? look.glideBack : look.glideIn * share ** 3);
                                markOut.fromX = markMover.x;
                                markOut.fromY = markMover.y;
                                markOut.fromScale = markShrink.scale;
                                markOut.fromOpacity = markShrink.opacity;
                                markOut.wait = wait;
                                markOut.ms = ms;
                                markOut.start();
                            }
                            function onMorphOver() { markMover.place(0, 0); }
                        }
                        ParallelAnimation {
                            id: markIn
                            property int ms: 200
                            XAnimator { target: markMover; from: 0; to: markMover.inward.x + look.glide.x * look.glideIn; duration: markIn.ms; easing.type: Easing.InOutCubic }
                            YAnimator { target: markMover; from: 0; to: markMover.inward.y + look.glide.y * look.glideIn; duration: markIn.ms; easing.type: Easing.InOutCubic }
                            ScaleAnimator { target: markShrink; from: 1; to: markMover.small; duration: markIn.ms; easing.type: Easing.InOutCubic }
                            OpacityAnimator { target: markShrink; from: 1; to: 0; duration: markIn.ms * 0.85 }
                        }
                        SequentialAnimation {
                            id: markOut
                            property int wait: 180
                            property int ms: 180
                            property real fromX: 0
                            property real fromY: 0
                            property real fromScale: 1
                            property real fromOpacity: 0
                            readonly property int curve: look.glide.x !== 0 || look.glide.y !== 0 ? Easing.OutQuart : Easing.InOutCubic
                            PauseAnimation { duration: markOut.wait }
                            ParallelAnimation {
                                XAnimator { target: markMover; from: markOut.fromX; to: 0; duration: markOut.ms; easing.type: markOut.curve }
                                YAnimator { target: markMover; from: markOut.fromY; to: 0; duration: markOut.ms; easing.type: markOut.curve }
                                ScaleAnimator { target: markShrink; from: markOut.fromScale; to: 1; duration: markOut.ms; easing.type: markOut.curve }
                                OpacityAnimator { target: markShrink; from: markOut.fromOpacity; to: 1; duration: markOut.ms }
                            }
                        }
                        Item {
                            id: markShrink
                            x: slice.markX
                            y: slice.markY
                    Item {
                        id: mark
                        readonly property var spec: look.labelSpec
                        /// A submenu slice's small chevron sits midway between
                        /// the mark's outer edge and the inner edge of the tick
                        /// ring, on the slice's centre line, equal gaps on both
                        /// sides (rule 2.23; maintainer 2026-12-05). Where there
                        /// is no tick ring (a fan's inner levels, petals) the
                        /// ring's place is the slice's rim. `reserve` is the room
                        /// the chevron and its two minimum gaps need beyond the
                        /// slice's edge; the fit below counts it, so a tight slice
                        /// shrinks its icon until both gaps are equal and at
                        /// least `minGap`.
                        readonly property real chevHalf: Math.max(4.5, 5.5 * look.zoom)
                        readonly property real minGap: Math.max(2, 3 * look.zoom)
                        readonly property real chevDepth: 0.6 * chevHalf + Math.max(1.5, 1.8 * look.zoom)
                        readonly property bool ticked: level.outerFrame && look.disc === "glass-disc" && look.shapeSpec.ticks?.band !== undefined
                        /// The tick ring's inner edge, as a radius.
                        readonly property real ringIn: ticked ? slice.lv.radius + look.shapeSpec.ticks.band.from * look.zoom : slice.r1
                        readonly property real reserve: slice.s.submenu === true ? Math.max(0, chevDepth + 2 * minGap - (ringIn - slice.r1)) : 0
                        readonly property real ux: look.px(0, 1, slice.s.center)
                        readonly property real uy: look.py(0, 1, slice.s.center)
                        readonly property real labelSize: (spec ? spec.size : 13) * look.zoom
                        // The theme's icon size, or smaller where the slice is
                        // narrow, so the icon (grown when aimed) is never cut.
                        readonly property real themeSide: spec ? labelSize * (slice.s.aimed ? spec.aimedIcon : spec.icon)
                                                               : Math.min(40 * look.zoom, (slice.r1 - slice.clearR) * 0.55)
                        readonly property real side: Math.min(themeSide, fitSide / (slice.petalAimed ? look.shapeSpec.aimedScale ?? 1 : 1))
                        readonly property real fitSide: largestSquare()
                        /// The icon's size at rest: what the bubble goes by.
                        /// Aiming draws Ember's smaller (aimedIcon), and the
                        /// opening scales it; neither makes it a small icon.
                        readonly property real restSide: Math.min(spec ? labelSize * spec.icon : themeSide, fitSide)
                        /// The largest upright square centred on the mark that
                        /// stays inside the slice's annular sector, padded.
                        function largestSquare() {
                            if (look._building)
                                return held.side;
                            const pad = 2 * look.zoom + slice.gapPx / 2;
                            // At the slice's own angle, so an icon keeps its
                            // size while a rotating pull turns the ring.
                            const back = -ringTurn * Math.PI / 180;
                            const x0 = slice.markX - slice.lv.x, y0 = slice.markY - slice.lv.y;
                            const x = x0 * Math.cos(back) - y0 * Math.sin(back), y = x0 * Math.sin(back) + y0 * Math.cos(back);
                            const outer = slice.r1 - pad - reserve, inner = slice.clearR + pad;
                            // The sides are half-planes while the slice spans
                            // less than half a turn; a wider one has room.
                            const sides = spanDeg < 180 ? [[rad(slice.s.from - ringTurn + slice.gapDeg), 1], [rad(slice.s.to - ringTurn - slice.gapDeg), -1]] : [];
                            function fits(h) {
                                if (Math.hypot(Math.max(0, Math.abs(x) - h), Math.max(0, Math.abs(y) - h)) < inner
                                        || Math.hypot(Math.abs(x) + h, Math.abs(y) + h) > outer)
                                    return false;
                                for (const [a, sign] of sides) {
                                    const nx = sign * Math.cos(a), ny = sign * Math.sin(a);
                                    if (x * nx + y * ny - h * (Math.abs(nx) + Math.abs(ny)) < pad)
                                        return false;
                                }
                                return true;
                            }
                            let low = 0, high = Math.max(0, outer - inner);
                            for (let i = 0; i < 12; ++i) {
                                const mid = (low + high) / 2;
                                if (fits(mid))
                                    low = mid;
                                else
                                    high = mid;
                            }
                            return held.side = 2 * low;
                        }
                        // The room the slice has round the mark, so a label never
                        // runs into its neighbours' (the Timepiece's status pie: two
                        // top slots side by side). A neighbour's mark is one chord
                        // away, along the tangent at the shared boundary (θ ± half
                        // the span); a box w by h takes w·|cos φ| + h·|sin φ| along
                        // a direction φ, and each mark may take half the chord
                        // toward each neighbour. Across the ring, the band.
                        readonly property real spanDeg: Math.min(360, Math.abs(slice.s.to - slice.s.from))
                        /// A rotating pull's turn: every fit is made at the
                        /// slice's own angle, center − turn (pie engine
                        /// docs/looks.md), so labels and icons hold their size.
                        readonly property real ringTurn: look.turnOf(slice.lv)
                        readonly property real ownCenter: slice.s.center - ringTurn
                        readonly property real chord: spanDeg >= 180 ? 2 * slice.distance
                                                    : 2 * slice.distance * Math.sin(spanDeg * Math.PI / 360) - 6 * look.zoom
                        readonly property real band: slice.r1 - slice.clearR - reserve
                        function rad(deg) { return deg * Math.PI / 180; }
                        /// The widest a box of height h may be in this slice.
                        function roomFor(h) {
                            let room = Infinity;
                            for (const phi of [ownCenter - spanDeg / 2, ownCenter + spanDeg / 2]) {
                                const c = Math.abs(Math.cos(rad(phi))), sn = Math.abs(Math.sin(rad(phi)));
                                if (c > 0.05)
                                    room = Math.min(room, (chord - h * sn) / c);
                            }
                            const c = Math.abs(Math.cos(rad(ownCenter))), sn = Math.abs(Math.sin(rad(ownCenter)));
                            if (sn > 0.05)
                                room = Math.min(room, (band - h * c) / sn);
                            // A petal: the widest box of height h whose corners
                            // stay inside the petal (an ellipse along the
                            // slice's direction), with a margin.
                            const axes = slice.outlined ? look.petalAxes : null;
                            if (axes) {
                                const L = axes.half * slice.kOutline * 0.9, W = axes.across * slice.kOutline * 0.88;
                                const dx = Math.sin(rad(ownCenter)), dy = -Math.cos(rad(ownCenter));
                                const inside = w => [[w / 2, h / 2], [w / 2, -h / 2]].every(([x, y]) => {
                                    const along = x * dx + y * dy, across = -x * dy + y * dx;
                                    return (along / L) ** 2 + (across / W) ** 2 <= 1;
                                });
                                let lo = 0, hi = 2 * Math.max(L, W);
                                for (let i = 0; i < 14; ++i) {
                                    const mid = (lo + hi) / 2;
                                    if (inside(mid))
                                        lo = mid;
                                    else
                                        hi = mid;
                                }
                                // Within the petal and clear of the neighbours' labels.
                                return Math.min(room, lo);
                            }
                            return Math.max(24 * look.zoom, room);
                        }
                        /// Whether h fits along the ring at the narrowest width.
                        function fitsHeight(h) {
                            for (const phi of [ownCenter - spanDeg / 2, ownCenter + spanDeg / 2]) {
                                if (24 * look.zoom * Math.abs(Math.cos(rad(phi))) + h * Math.abs(Math.sin(rad(phi))) > chord)
                                    return false;
                            }
                            return true;
                        }
                        readonly property real textPx: Math.max(10, (spec ? spec.size : 13) * look.zoom)
                        // A text label: the largest size at which it fits on
                        // one line, or on two broken between words; at the
                        // smallest size it elides.
                        readonly property real widest: Math.max(40, band * 1.1)
                        readonly property string labelText: slice.s.label
                        /// The fits' last values, kept while `look._building`
                        /// (a plain object: writing it notifies nothing).
                        readonly property var held: ({ side: 0, label: { size: 10, lines: 1, width: 0 } })
                        readonly property var fit: look._building ? held.label : (held.label = fitLabel())
                        readonly property int lines: fit.lines
                        readonly property real labelWidth: fit.width
                        function fitLabel() {
                            const text = labelText ?? "";
                            const words = text.split(" ");
                            const lineAt = metrics.height / textPx;
                            const wide = t => metrics.advanceWidth(t) / textPx;
                            // The longer line of the best two-line break.
                            let two = Infinity;
                            for (let i = 1; i < words.length; ++i)
                                two = Math.min(two, Math.max(wide(words.slice(0, i).join(" ")), wide(words.slice(i).join(" "))));
                            const min = Math.max(8, Math.round(textPx * 0.45));
                            for (let size = Math.round(textPx); size >= min; --size) {
                                const h = size * lineAt;
                                const room1 = Math.min(widest, roomFor(h));
                                if (wide(text) * size <= room1)
                                    return { size: size, lines: 1, width: room1 };
                                const room2 = Math.min(widest, roomFor(2 * h));
                                if (two * size + 1 <= room2)
                                    return { size: size, lines: 2, width: room2 };
                            }
                            const h = min * lineAt;
                            const lines = words.length > 1 && fitsHeight(2 * h) ? 2 : 1;
                            return { size: min, lines: lines, width: Math.min(widest, roomFor(lines * h)) };
                        }
                        FontMetrics {
                            id: metrics
                            font.family: look.labelFace ? look.labelFace.family : look.systemFamily
                            font.styleName: look.labelFace ? look.labelFace.style : ""
                            font.weight: look.labelFace ? look.labelFace.weight : look.systemWeight
                            font.pixelSize: mark.textPx
                        }
                        objectName: "mark"
                        visible: !look.slicesContentHidden
                        /// The item is still loading (decision 46): a spinner
                        /// where its icon would be.
                        readonly property bool busy: slice.s.busy === true
                        x: -width / 2
                        y: -height / 2
                        width: icon.valid ? side : labelWidth
                        height: icon.valid ? side : label.implicitHeight
                        scale: slice.ownScale * slice.petalGrow
                        ThemeIcon {
                            id: icon
                            objectName: "icon"
                            rotation: -level.ringTurn // upright while the ring turns
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: mark.side; height: mark.side
                            name: slice.s.icon
                            // The app the slice starts (appId), so an app that
                            // borrows a common icon name gets its own.
                            app: slice.s.appId ?? ""
                            color: slice.labelColor
                            visible: valid && !mark.busy
                        }
                        Shape {
                            id: chevron
                            objectName: "chevron"
                            visible: slice.s.submenu === true
                            // The mark's extent along the centre line, and the
                            // midpoint to the tick ring's inner edge, on screen
                            // (the mark's own scale is undone for the position).
                            readonly property real k: Math.max(0.3, mark.scale)
                            readonly property real edge: (icon.valid ? mark.side * (Math.abs(mark.ux) + Math.abs(mark.uy)) / 2
                                : Math.abs(mark.ux) * mark.width / 2 + Math.abs(mark.uy) * mark.height / 2) * k
                            readonly property real mid: (edge + mark.ringIn - slice.distance) / 2 / k
                            readonly property real half: mark.chevHalf / k
                            x: mark.width / 2 + mark.ux * mid - half
                            y: mark.height / 2 + mark.uy * mid - half
                            width: 2 * half
                            height: width
                            rotation: slice.s.center
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: slice.labelColor
                                strokeWidth: Math.max(1.5, 1.8 * look.zoom)
                                capStyle: ShapePath.RoundCap
                                joinStyle: ShapePath.RoundJoin
                                startX: 0; startY: chevron.half * 1.3
                                PathLine { x: chevron.half; y: chevron.half * 0.7 }
                                PathLine { x: chevron.half * 2; y: chevron.half * 1.3 }
                            }
                        }
                        // A busy slice's spinner. PLACEHOLDER: the artbook draws
                        // no spinner; Ember's tick color on a small arc turning
                        // once a second at the All effects speed (integration
                        // session, 2026-12-01), until the artbook draws one.
                        Shape {
                            id: spinner
                            objectName: "busySpinner"
                            visible: mark.busy
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: icon.valid ? (mark.side - height) / 2 : (parent.height - height) / 2
                            width: mark.side * 0.7
                            height: width
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                fillColor: "transparent"
                                strokeColor: look.colors.tick
                                strokeWidth: Math.max(1.5, 2 * look.zoom)
                                capStyle: ShapePath.RoundCap
                                PathAngleArc {
                                    centerX: spinner.width / 2
                                    centerY: spinner.height / 2
                                    radiusX: spinner.width / 2 - 2
                                    radiusY: spinner.height / 2 - 2
                                    startAngle: -90
                                    sweepAngle: 270
                                }
                            }
                            RotationAnimation on rotation {
                                from: 0
                                to: 360
                                direction: RotationAnimation.Clockwise
                                duration: Math.max(1, 1000 * look.motionScale)
                                loops: Animation.Infinite
                                running: spinner.visible && look.motionScale > 0
                            }
                        }
                        HeldText {
                            renderType: look.textRenderType
                            id: label
                            objectName: "label"
                            rotation: -level.ringTurn // upright while the ring turns
                            anchors.fill: parent
                            visible: !icon.valid && !mark.busy
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            // Break between words only: a word too long for the
                            // slice shrinks (fitLabel), then elides, never splits.
                            wrapMode: Text.WordWrap
                            maximumLineCount: mark.lines
                            elide: Text.ElideRight
                            text: mark.labelText
                            color: slice.labelColor
                            size: mark.fit.size
                            font.family: look.labelFace ? look.labelFace.family : look.systemFamily
                            font.styleName: look.labelFace ? look.labelFace.style : ""
                            font.weight: look.labelFace ? look.labelFace.weight : look.systemWeight
                        }
                    }
                        }
                    }
                }
            }

            // ---- a list: below the third level (rule 2.23) ----
            // A list is its plate: one plate behind every row, with the pie
            // disc's glass (the theme's texture opacity; Ember 0.93), so what
            // shows through is the same everywhere on it (the maintainer,
            // 2026-12-10: "Make the list glassy too"). The plate and all it
            // holds are drawn opaque into one layer, and the glass applies to
            // the layer: rows, tints, separators and text add no transparency
            // of their own. Rows draw only the aim or pull tint and a separator
            // on the plate; a gap is an empty row of it. (Live walk
            // shift-list-2: each row was its own translucent rectangle with a
            // border, and Qt Quick draws no fill under a border, so the seams
            // between rows showed the window behind as dashes.)
            Item {
                id: listPlate
                visible: level.isList && !level.shownAsNode
                objectName: "listPlate-" + level.levelIndex
                x: level.cx
                y: level.cy
                width: level.isList ? (level.lv.width ?? 0) : 0
                // The whole plate: header, rows and separator rows (the pie
                // engine's `height`; an engine before it has rows only).
                height: !level.isList ? 0 : (level.lv.height ?? (level.lv.rowHeight ?? 0) * level.sliceCount)
                /// The disc's glass: how much of the plate covers what is behind.
                readonly property real glass: look.textureSpec.opacity ?? 1
                opacity: level.progress * glass
                // One layer, so the opacity applies to the list as a whole
                // and not to each of its overlapping parts.
                layer.enabled: opacity < 1
                transform: Scale { yScale: 0.92 + 0.08 * level.progress }
                /// The themed list's sizes (rule 2.42) are plate p. 60's
                /// (artbook ed. 5.17, its generator's `menuList`), at the pie's
                /// zoom: a rounded plate, the aimed row inset with rounded
                /// corners, a mark (check box, radio dot or icon) left of the
                /// label, the shortcut and the chevron on the right.
                readonly property real z1: look.zoom
                readonly property real radius: look.disc === "petals" ? look.shapeSpec.cornerRadius * 0.4 : 16 * z1
                readonly property real headerHeight: level.isList ? (level.lv.headerHeight ?? 0) : 0
                Rectangle {
                    anchors.fill: parent
                    radius: listPlate.radius
                    color: Qt.alpha(look.colors.surface, 1)
                }
                // The header names the target (rule 2.42): the level's name,
                // its line below, and a rule of ticks as on the clock's rim.
                Item {
                    id: listHeader
                    objectName: "listHeader"
                    visible: listPlate.headerHeight > 0
                    width: listPlate.width
                    height: listPlate.headerHeight
                    readonly property real k: height / 58 // the plate's header is 58 high
                    readonly property string line: level.lv ? (level.lv.description ?? "") : ""
                    HeldText {
                        objectName: "listHeaderTitle"
                        renderType: look.textRenderType
                        visible: !look.slicesContentHidden
                        x: 12 * listPlate.z1
                        width: parent.width - 24 * listPlate.z1
                        y: (listHeader.line.length > 0 ? 20 : 26) * listHeader.k - height / 2
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        text: level.lv ? (level.lv.label ?? "") : ""
                        color: look.colors.hubLabel ?? look.colors.label
                        size: Math.max(10, (look.labelSpec ? look.labelSpec.size : 13) * 1.1 * look.zoom)
                        font.weight: Font.DemiBold
                    }
                    HeldText {
                        objectName: "listHeaderLine"
                        renderType: look.textRenderType
                        visible: !look.slicesContentHidden && listHeader.line.length > 0
                        x: 12 * listPlate.z1
                        width: parent.width - 24 * listPlate.z1
                        y: 38 * listHeader.k - height / 2
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        text: listHeader.line
                        color: look.colors.labelMuted ?? look.colors.label
                        size: Math.max(9, (look.labelSpec ? look.labelSpec.size : 13) * 0.85 * look.zoom)
                    }
                    // 25 ticks from side to side, every sixth long (the hours).
                    Repeater {
                        model: listHeader.visible ? 25 : 0
                        delegate: Rectangle {
                            required property int index
                            readonly property bool major: index % 6 === 0
                            objectName: "headerTick"
                            width: major ? 2 : 1
                            height: (major ? 9 : 4) * listHeader.k
                            x: Math.round(16 * listPlate.z1 + index * (listPlate.width - 32 * listPlate.z1) / 24 - width / 2)
                            y: listHeader.height - 2 * listHeader.k - height
                            color: major ? look.colors.tick : look.colors.tickMinor
                        }
                    }
                }
                Repeater {
                    model: level.isList ? level.sliceCount : 0
                    delegate: Rectangle {
                        id: row
                        required property int index
                        // A pie that becomes a list keeps its level: for a
                        // moment a row may outlive the slice it showed.
                        readonly property var s: level.lv && index < level.lv.slices.length ? level.lv.slices[index] : ({ label: "", enabled: true, gap: true })
                        readonly property bool gap: s.gap === true
                        readonly property real rowH: level.lv ? level.lv.rowHeight : 0
                        /// The row's top on the plate (the engine's `rowY`).
                        readonly property real rowTop: s.rowY ?? index * rowH
                        /// The separator row above this one (rule 2.42), when
                        /// the engine left room for it.
                        readonly property real separatorRoom: {
                            if (index === 0 || s.separator !== true || !level.lv)
                                return 0;
                            const before = level.lv.slices[index - 1];
                            return before && before.rowY !== undefined ? rowTop - before.rowY - rowH : 0;
                        }
                        readonly property bool pull: s.control === "pull"
                        readonly property color ink: pull ? (look.colors.dangerLabel ?? look.colors.label) : s.aimed ? look.colors.accentLabel : look.colors.label
                        objectName: "row-" + level.levelIndex + "-" + index
                        Accessible.role: Accessible.MenuItem
                        Accessible.name: s.label ?? ""
                        // As a pie slice's: a badge the list does not draw is still read.
                        Accessible.description: {
                            const said = s.accessibleDescription ?? s.description ?? "";
                            return s.badge ? (said ? said + ", " + s.badge : s.badge) : said;
                        }
                        Accessible.ignored: look.unheard || gap
                        Accessible.checkable: s.flip === true || s.radio === true
                        Accessible.checked: (s.flip === true || s.radio === true) && s.checked === true
                        Accessible.selected: s.aimed === true && !look.unheard
                        Accessible.focused: s.aimed === true && !look.unheard
                        enabled: s.enabled !== false
                        // The aimed row is inset in the plate, with rounded
                        // corners; every row keeps that box, so its parts sit
                        // in the same place aimed or not.
                        readonly property real inset: 6 * listPlate.z1
                        x: inset
                        y: rowTop + 2 * listPlate.z1
                        width: listPlate.width - 2 * inset
                        height: Math.max(0, rowH - 4 * listPlate.z1)
                        radius: look.disc === "petals" ? listPlate.radius : 8 * listPlate.z1
                        // Only the tint: the plate is behind. A pull's tint
                        // is opaque (a tint of the surface), the accent too.
                        color: gap ? "transparent"
                            : pull ? Qt.tint(look.colors.surface, Qt.alpha(look.colors.danger ?? look.colors.fill, s.aimed ? 0.35 : 0.1))
                            : s.aimed ? look.colors.accent : "transparent"
                        // A separator: a row of ticks above this one, the
                        // section's name at its right in the accent.
                        Item {
                            id: separatorRow
                            objectName: "rowSeparator"
                            visible: row.separatorRoom > 0 && !row.gap
                            x: -row.inset
                            y: -2 * listPlate.z1 - row.separatorRoom
                            width: listPlate.width
                            height: row.separatorRoom
                            readonly property string name: (row.s.section ?? "").toUpperCase()
                            Text {
                                id: sectionName
                                objectName: "rowSection"
                                renderType: look.textRenderType
                                visible: separatorRow.name.length > 0 && !look.slicesContentHidden
                                anchors.right: parent.right
                                anchors.rightMargin: 16 * listPlate.z1
                                anchors.verticalCenter: parent.verticalCenter
                                text: separatorRow.name
                                color: look.colors.accent
                                font.pixelSize: Math.max(8, 11 * listPlate.z1)
                                font.weight: Font.Bold
                                font.letterSpacing: 1.5 * listPlate.z1
                            }
                            // 30 ticks from side to side, every fifth long,
                            // clear of the section's name.
                            Repeater {
                                model: separatorRow.visible ? 30 : 0
                                delegate: Rectangle {
                                    required property int index
                                    readonly property bool major: index % 5 === 0
                                    readonly property real at: 20 * listPlate.z1 + index * (listPlate.width - 40 * listPlate.z1) / 29
                                    objectName: "separatorTick"
                                    visible: !sectionName.visible || at < sectionName.x - 6 * listPlate.z1
                                    width: Math.max(1, 1.5 * listPlate.z1)
                                    height: (major ? 6 : 3) * listPlate.z1
                                    x: Math.round(at - width / 2)
                                    y: (separatorRow.height - height) / 2
                                    color: major ? look.colors.tick : look.colors.tickMinor
                                }
                            }
                        }
                        // What the row's text dims with: a disabled row keeps
                        // the plate, only its parts dim.
                        readonly property real ownOpacity: s.enabled !== false ? 1 : (look.shapeSpec.dimmedOpacity ?? 0.35)
                        readonly property bool shown: !look.slicesContentHidden && !gap
                        /// Where the mark (check box, radio dot or icon) is
                        /// centred, and where the label starts.
                        readonly property real markX: 22 * listPlate.z1 - inset
                        // A check box: a flip row (rule 2.26).
                        Rectangle {
                            objectName: "rowCheck"
                            visible: row.shown && row.s.flip === true
                            readonly property bool on: row.s.checked === true
                            width: 14 * listPlate.z1; height: width
                            x: row.markX - width / 2
                            anchors.verticalCenter: parent.verticalCenter
                            radius: 3 * listPlate.z1
                            opacity: row.ownOpacity
                            color: on ? (row.s.aimed ? look.colors.accentLabel : look.colors.accent) : "transparent"
                            border.width: 2 * listPlate.z1
                            border.color: row.s.aimed ? look.colors.accentLabel : on ? look.colors.accent : Qt.alpha(look.colors.label, 0.6)
                            Shape {
                                anchors.fill: parent
                                visible: parent.on
                                preferredRendererType: Shape.CurveRenderer
                                ShapePath {
                                    strokeColor: row.s.aimed ? look.colors.accent : look.colors.accentLabel
                                    strokeWidth: 2.2 * listPlate.z1
                                    fillColor: "transparent"
                                    capStyle: ShapePath.RoundCap
                                    joinStyle: ShapePath.RoundJoin
                                    startX: 3 * listPlate.z1; startY: 7 * listPlate.z1
                                    PathLine { x: 6 * listPlate.z1; y: 10 * listPlate.z1 }
                                    PathLine { x: 11 * listPlate.z1; y: 4 * listPlate.z1 }
                                }
                            }
                        }
                        // A radio dot: a radio option of its own (rule 2.27
                        // in a list), filled for the current choice.
                        Rectangle {
                            objectName: "rowRadio"
                            visible: row.shown && row.s.radio === true && row.s.flip !== true
                            readonly property bool on: row.s.checked === true
                            width: 12 * listPlate.z1; height: width
                            x: row.markX - width / 2
                            anchors.verticalCenter: parent.verticalCenter
                            radius: width / 2
                            opacity: row.ownOpacity
                            color: on ? (row.s.aimed ? look.colors.accentLabel : look.colors.accent) : "transparent"
                            border.width: 2 * listPlate.z1
                            border.color: row.s.aimed ? look.colors.accentLabel : on ? look.colors.accent : Qt.alpha(look.colors.label, 0.6)
                        }
                        // Otherwise the item's icon, as the pie's slice shows it.
                        ThemeIcon {
                            id: rowIcon
                            objectName: "rowIcon"
                            visible: row.shown && row.s.flip !== true && row.s.radio !== true && valid && row.s.busy !== true
                            width: 18 * listPlate.z1; height: width
                            x: row.markX - width / 2
                            anchors.verticalCenter: parent.verticalCenter
                            name: row.s.icon ?? ""
                            app: row.s.appId ?? ""
                            color: row.ink
                            opacity: row.ownOpacity
                        }
                        Text {
                            id: rowLabel
                            renderType: look.textRenderType
                            anchors.verticalCenter: parent.verticalCenter
                            x: 44 * listPlate.z1 - row.inset
                            // Clear of the shortcut and the submenu's chevron.
                            width: Math.max(0, (rowShortcut.visible ? rowShortcut.x - 8 * listPlate.z1 : rowChevron.visible ? rowChevron.x - 6 * listPlate.z1 : row.width - 10 * listPlate.z1) - x)
                            elide: Text.ElideRight
                            visible: row.shown
                            objectName: "rowLabel"
                            text: row.s.label
                            // A disabled row keeps the plate: only its text dims.
                            opacity: row.ownOpacity
                            color: row.ink
                            font.pixelSize: Math.max(10, (look.labelSpec ? look.labelSpec.size : 13) * look.zoom)
                            font.weight: row.s.aimed ? Font.DemiBold : Font.Normal
                        }
                        // The shortcut on the right, quieter than the label.
                        Text {
                            id: rowShortcut
                            objectName: "rowShortcut"
                            renderType: look.textRenderType
                            visible: row.shown && (row.s.shortcut ?? "").length > 0
                            anchors.verticalCenter: parent.verticalCenter
                            x: (rowChevron.visible ? rowChevron.x - 8 * listPlate.z1 : row.width - 10 * listPlate.z1) - implicitWidth
                            text: row.s.shortcut ?? ""
                            opacity: row.ownOpacity
                            color: row.s.aimed ? row.ink : (look.colors.labelMuted ?? look.colors.label)
                            font.pixelSize: Math.max(9, (look.labelSpec ? look.labelSpec.size : 13) * 0.87 * look.zoom)
                            // In the system's fixed-width font, as menus'
                            // shortcuts in the Qt style (Ember: IBM Plex Mono;
                            // the maintainer, 2026-12-26).
                            font.family: SystemFonts.fixed.family
                            font.styleName: SystemFonts.fixed.styleName
                        }
                        // A submenu's chevron at the row's right edge, as the
                        // themed list's plate draws it (artbook ed. 5.17 p. 60).
                        Shape {
                            id: rowChevron
                            objectName: "rowChevron"
                            visible: rowLabel.visible && !!row.s.submenu
                            width: 6 * listPlate.z1; height: 12 * listPlate.z1
                            x: row.width - 10 * listPlate.z1 - width
                            anchors.verticalCenter: parent.verticalCenter
                            opacity: row.ownOpacity
                            preferredRendererType: Shape.CurveRenderer
                            ShapePath {
                                strokeColor: row.ink
                                strokeWidth: 2 * listPlate.z1
                                fillColor: "transparent"
                                capStyle: ShapePath.RoundCap
                                joinStyle: ShapePath.RoundJoin
                                startX: 1 * listPlate.z1; startY: 1 * listPlate.z1
                                PathLine { x: 5 * listPlate.z1; y: 6 * listPlate.z1 }
                                PathLine { x: 1 * listPlate.z1; y: 11 * listPlate.z1 }
                            }
                        }
                    }
                }
                // The plate's edge, drawn over it (never over the window).
                Rectangle {
                    anchors.fill: parent
                    radius: listPlate.radius
                    color: "transparent"
                    border.color: look.colors.surfaceEdge
                }
            }
        }
    }

    // Everything drawn sits on one stage, so closing and zoom act on the whole pie.
    Item {
        id: stage
        anchors.fill: parent
        readonly property var root: look.shown.length > 0 ? look.shown[0] : null
        readonly property real closeScale: look.toOf("close") + (1 - look.toOf("close")) * look.closeProgress
        readonly property real closeOpacity: look.opacityFromOf("close") + (1 - look.opacityFromOf("close")) * look.closeProgress
        // Not 0 while it waits: Qt Quick draws nothing then, and the first
        // frame that is seen would have everything to do.
        opacity: look._swapWaiting ? 0.002 : look.closing ? closeOpacity : 1
        transform: Scale {
            origin.x: stage.root ? stage.root.x : 0
            origin.y: stage.root ? stage.root.y : 0
            xScale: stage.closeScale * look.zoomScale
            yScale: stage.closeScale * look.zoomScale
        }

        // Links between the nodes of a chain; each draws on.
        Repeater {
            model: look.controller.mode === PieController.NodeChain ? Math.max(0, look.shown.length - 1) : 0
            delegate: Shape {
                id: link
                required property int index
                readonly property var a: look.shown[index]
                readonly property var b: look.shown[index + 1]
                readonly property string key: look.has("submenuLink") ? "submenuLink" : "submenu"
                property real drawn: 0
                /// The level it leaves from, which may still be sliding to its node's place.
                property Item from: null
                anchors.fill: parent
                visible: a && b && !a.hidden && !b.hidden && !b.inPlace && !look.drawnElsewhere(b)
                preferredRendererType: Shape.CurveRenderer
                Component.onCompleted: {
                    from = levelRepeater.itemAt(index);
                    drawOn.start();
                }
                readonly property real fromX: a ? a.x + (from ? from.slideX : 0) : 0
                readonly property real fromY: a ? a.y + (from ? from.slideY : 0) : 0
                NumberAnimation {
                    id: drawOn
                    target: link; property: "drawn"; from: 0; to: 1
                    duration: look.ms(link.key, "submenu")
                    easing.type: look.easingOf(link.key)
                    easing.bezierCurve: look.curveOf(link.key)
                }
                ShapePath {
                    strokeColor: look.colors.link
                    strokeWidth: 2 * look.zoom
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    startX: link.fromX; startY: link.fromY
                    PathLine {
                        x: link.b ? link.fromX + (link.b.x - link.fromX) * link.drawn : 0
                        y: link.b ? link.fromY + (link.b.y - link.fromY) * link.drawn : 0
                    }
                }
            }
        }

        // ---- the pie on its way to a control, or back ----
        // Under the levels: the slices' icons slide over it.
        MorphRing {
            id: morphRing
            objectName: "morphRing"
            theme: look.activeTheme
            from: look.ringDrawn ? look._morph.from : null
            slice: look.ringDrawn ? look._morph.slice ?? null : null
            to: look.ringDrawn ? look._morph.to : null
            stays: look.ringDrawn && look._morph.stays
            zoom: look.zoom
            gatherMs: Math.max(1, look.morphMs("controlGather", 200))
            becomeMs: Math.max(1, look.morphMs("controlBecome", 320))
            returnMs: Math.max(1, look.morphMs("controlReturn", 360))
            roundMs: Math.max(1, look.morphMs("controlHold", 360))
            onDone: look.endMorph()
        }

        Repeater {
            model: look.folding
            delegate: levelDelegate
        }
        // The count is set, not bound: building a level can reach back into
        // `shown`, which a binding on the model reported as a loop.
        Repeater {
            id: levelRepeater
            model: levelModel
            delegate: levelDelegate
            Component.onCompleted: levelModel.follow()
        }
        ListModel {
            id: levelModel
            /// One entry per shown level, added and removed at the end only,
            /// so a level's delegate lives as long as the level: a new level
            /// blooms by being made, and the pies before it stay as they are.
            /// A control that opens over a pie, or closes to it, leaves the
            /// pie's own delegate alone: its slices are what the morph moves.
            /// A submenu leaves its parent's alone too, slices and all, and
            /// Back finds it ready: it regrows from its node with the design's
            /// timing (submenuRegrow) instead of being made again and running
            /// its opening from nothing (round 33, the maintainer, 2026-12-17:
            /// keep the first pie ready). A fresh pie starts from none
            /// (`shown` is emptied first), so all of its levels bloom.
            function follow() {
                const n = look.shown.length;
                while (count > n)
                    remove(count - 1);
                while (count < n)
                    append({ level: count });
            }
        }
        Connections {
            target: look
            function onShownChanged() { levelModel.follow() }
        }

        // ---- the aim hand ----
        Item {
            id: hand
            readonly property var lv: look._morph !== null ? look._morph.from : look.shown.length > 0 ? look.shown[look.shown.length - 1] : null
            readonly property var aimedSlice: look.morphing ? null : lv && !look.drawnElsewhere(lv) && look.controller.aimedIndex >= 0 ? lv.slices.find(s => s.index === look.controller.aimedIndex) ?? null : null
            readonly property real pointerAngle: lv ? (Math.atan2(look.controller.pointer.y - lv.y, look.controller.pointer.x - lv.x) * 180 / Math.PI + 90 + 360) % 360 : 0
            // An aimed slice of a ring turned by a pull points where it is drawn.
            readonly property real angle: look.handOnPointer || !aimedSlice ? pointerAngle : aimedSlice.center + look.turnFor(look.shown.length - 1)
            // A hubless fan has no hub to carry the hand: The Timepiece's widget is there.
            readonly property bool wanted: lv !== null && lv.form !== PieController.List && !look.drawnElsewhere(lv) && aimedSlice !== null && !look.closing && lv.hubless !== true
                                           && (look.handArc !== null || look.shapeSpec.aimHandWidth > 0)
                                           && !(look.regrowing?.waitingToRegrow === true)
            readonly property real zoom: look.zoom
            visible: wanted || opacity > 0.001 // an animator writes its value only at its end
            opacity: wanted ? 1 : 0
            // On the render thread: it goes while a control is being made.
            Behavior on opacity { OpacityAnimator { duration: look.ms("aimHandFade", "aim"); easing.type: look.easingOf("aimHandFade"); easing.bezierCurve: look.curveOf("aimHandFade") } }
            // Grows with a pie coming back out of its node, from the node's place.
            x: (lv ? lv.x : 0) + (look.regrowing ? look.regrowing.slideX : 0)
            y: (lv ? lv.y : 0) + (look.regrowing ? look.regrowing.slideY : 0)
            scale: look.regrowing ? look.regrowing.growScale : 1
            rotation: angle
            // Following the pointer: a short lag; stepping by keys: a swing.
            Behavior on rotation {
                RotationAnimation {
                    direction: RotationAnimation.Shortest
                    duration: look.handOnPointer ? look.ms("aimHand", "hand") : (look.has("aimHandSwing") ? look.ms("aimHandSwing", "aim") : look.ms("aimHand", "aim"))
                    easing.type: look.handOnPointer || !look.has("aimHandSwing") ? look.easingOf("aimHand") : look.easingOf("aimHandSwing")
                    easing.bezierCurve: look.handOnPointer || !look.has("aimHandSwing") ? look.curveOf("aimHand") : look.curveOf("aimHandSwing")
                }
            }
            // Version 2 (Ember): an arc on the hub's edge and a notch pointing out.
            Shape {
                id: handShape
                readonly property var spec: look.handArc
                readonly property real hubR: hand.lv ? hand.lv.hubRadius : 0
                readonly property real span: hand.aimedSlice ? hand.aimedSlice.to - hand.aimedSlice.from : 0
                readonly property real half: spec ? Math.min(spec.spanFraction * span, spec.maxHalfSpan) : 0
                visible: spec !== null
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    fillColor: look.colors.accent
                    strokeColor: "transparent"
                    fillRule: ShapePath.OddEvenFill
                    id: arcPath
                    readonly property real rOut: handShape.hubR
                    readonly property real rIn: handShape.spec ? Math.max(0, handShape.hubR - handShape.spec.depth * hand.zoom) : 0
                    PathAngleArc { centerX: 0; centerY: 0; radiusX: arcPath.rOut; radiusY: arcPath.rOut; startAngle: -90 - handShape.half; sweepAngle: 2 * handShape.half; moveToStart: true }
                    PathAngleArc { centerX: 0; centerY: 0; radiusX: arcPath.rIn; radiusY: arcPath.rIn; startAngle: -90 + handShape.half; sweepAngle: -2 * handShape.half; moveToStart: false }
                }
                ShapePath {
                    fillColor: look.colors.accent
                    strokeColor: "transparent"
                    id: notchPath
                    readonly property real r0: handShape.spec ? handShape.hubR + handShape.spec.notchFrom * hand.zoom : 0
                    readonly property real r1: handShape.spec ? handShape.hubR + handShape.spec.notchTo * hand.zoom : 0
                    readonly property real w: handShape.spec ? handShape.spec.notchWidth / 2 : 0
                    startX: look.px(0, r0, -w); startY: look.py(0, r0, -w)
                    PathLine { x: look.px(0, notchPath.r0, notchPath.w); y: look.py(0, notchPath.r0, notchPath.w) }
                    PathLine { x: 0; y: -notchPath.r1 }
                    PathLine { x: look.px(0, notchPath.r0, -notchPath.w); y: look.py(0, notchPath.r0, -notchPath.w) }
                }
            }
            // Version 1: a thin accent line that ends in a nub on the rim.
            Rectangle {
                antialiasing: true
                readonly property real w: look.shapeSpec.aimHandWidth * hand.zoom
                visible: look.handArc === null
                x: -w / 2
                y: hand.lv ? -hand.lv.radius : 0
                width: w
                height: hand.lv ? hand.lv.radius - hand.lv.hubRadius : 0
                color: look.colors.accent
                radius: w / 2
            }
            Rectangle {
                antialiasing: true
                readonly property real d: look.shapeSpec.aimHandWidth * 4 * hand.zoom
                visible: look.handArc === null
                x: -d / 2
                y: hand.lv ? -hand.lv.radius - d / 2 : 0
                width: d; height: d; radius: d / 2
                color: look.colors.accent
            }
        }

        // ---- the tick ring round a reel (rule 1.17; maintainer, 2026-12-04):
        // tick-tock-controls draws the reel inside the level's radius, the
        // look keeps the pie's band, rim and ticks round it ----
        // It follows the control's own place, size and zoom as they are, not
        // the pie drawn while a zoom settles, so it is kept out of the
        // stage's zoom scale. The ring is drawn once, round its own centre at
        // the size it appears at, and only moved and scaled from then on: a
        // notch changes two transforms, no path and no stroke (round 30: the
        // reel's zoom lagged while every tick was drawn again).
        Item {
            id: reelRing
            objectName: "reelRing"
            readonly property var lv: look._live ? look._live.level : null
            readonly property bool wanted: lv !== null && lv.hidden !== true && look.disc === "glass-disc"
                && (lv.form === PieController.Reel || (look.controlRingShown && lv.form === PieController.Control))
                && !look.controlDrawsRing
            /// The control's own place, size and zoom where the engine has
            /// them (no radius with no control open); else the level's, at the pie's
            /// zoom. One value: a size is never seen with another zoom.
            readonly property var place: {
                const c = look.controller;
                if ((c.controlZoom ?? 0) > 0 && (c.controlRadius ?? 0) > 0)
                    return { x: c.controlCenter.x, y: c.controlCenter.y, radius: c.controlRadius, zoom: c.controlZoom };
                return lv ? { x: lv.x, y: lv.y, radius: lv.radius, zoom: look._live.zoom } : { x: 0, y: 0, radius: 0, zoom: 1 };
            }
            /// How large it is drawn now: the size at `controlRingZoom` while
            /// the control eases there, else the size the engine gives.
            readonly property real drawnRadius: look.controlRingZoom > 0 ? place.radius * look.controlRingZoom / place.zoom : place.radius
            /// What the ring was drawn at. It changes only when a ring
            /// appears, or one whose radius is another multiple of its zoom.
            property real baseRadius: 0
            property real baseZoom: 1
            function settleBase() {
                if (!wanted || place.radius <= 0)
                    return;
                if (baseRadius > 0 && Math.abs(place.radius / place.zoom * baseZoom / baseRadius - 1) < 1e-3)
                    return;
                baseZoom = place.zoom;
                baseRadius = place.radius;
            }
            onWantedChanged: settleBase()
            onPlaceChanged: settleBase()
            Component.onCompleted: settleBase()

            anchors.fill: parent
            visible: wanted && !look.ringDrawn // MorphRing has the ring till then
            opacity: look.opacityFromOf("open") + (1 - look.opacityFromOf("open")) * look.hubProgress
            transform: Scale {
                origin.x: stage.root ? stage.root.x : 0
                origin.y: stage.root ? stage.root.y : 0
                xScale: 1 / look.zoomScale
                yScale: xScale
            }
            Shape {
                id: reelRingShape
                objectName: "reelRingShape"
                readonly property var ticks: look.shapeSpec.ticks ?? null
                readonly property real r0: reelRing.baseRadius
                readonly property real r1: r0 * (look.shapeSpec.discOuter ?? 1)
                readonly property real zoom: reelRing.baseZoom
                x: look.controlRingCenter?.x ?? reelRing.place.x
                y: look.controlRingCenter?.y ?? reelRing.place.y
                transformOrigin: Item.TopLeft // the ring's centre: its paths are round (0, 0)
                scale: r0 > 0 ? reelRing.drawnRadius / r0 : 1
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    fillColor: look.colors.surface
                    strokeColor: "transparent"
                    fillRule: ShapePath.OddEvenFill
                    PathAngleArc { radiusX: reelRingShape.r1; radiusY: radiusX; startAngle: 0; sweepAngle: 360; moveToStart: true }
                    PathAngleArc { radiusX: reelRingShape.r0; radiusY: radiusX; startAngle: 0; sweepAngle: 360; moveToStart: true }
                }
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: look.colors.surfaceEdge
                    strokeWidth: look.shapeSpec.edgeWidth * reelRingShape.zoom
                    PathAngleArc { radiusX: reelRingShape.r1; radiusY: radiusX; startAngle: 0; sweepAngle: 360; moveToStart: true }
                }
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: reelRingShape.ticks && reelRingShape.ticks.band !== undefined ? look.colors.tickMinor : look.colors.tick
                    strokeWidth: (reelRingShape.ticks ? reelRingShape.ticks.width : 1) * reelRingShape.zoom
                    capStyle: ShapePath.RoundCap
                    PathMultiline {
                        paths: {
                            const t = reelRingShape.ticks;
                            const R = reelRingShape.r0, outer = reelRingShape.r1;
                            if (!t || t.count <= 0 || R <= 0)
                                return [];
                            const band = outer - R, z = reelRingShape.zoom;
                            const ri = t.band !== undefined ? R + t.band.from * z : outer - band * 0.5;
                            const ro = t.band !== undefined ? R + t.band.to * z : outer - band * 0.06;
                            const out = [];
                            for (let i = 0; i < t.count; ++i) {
                                const a = i * 360 / t.count;
                                out.push([Qt.point(look.px(0, ro, a), look.py(0, ro, a)), Qt.point(look.px(0, ri, a), look.py(0, ri, a))]);
                            }
                            return out;
                        }
                    }
                }
            }
        }

        // ---- the hub of the newest pie: what the pie was summoned on, or the
        // aimed slice's name and its line of metadata (rule 1.3) ----
        Rectangle {
            antialiasing: true
            id: hub
            // In the morph, the pie's still: its name stays, and MorphRing draws the disc.
            readonly property var lv: look._morph !== null ? look._morph.from : look.shown.length > 0 ? look.shown[look.shown.length - 1] : null
            readonly property real grow: look.fromOf("open") + (1 - look.fromOf("open")) * look.hubProgress
            objectName: "hub"
            // A pie coming back out of its node: its node stands for the hub
            // through the delay, then the hub grows with the pie.
            visible: lv !== null && lv.form !== PieController.List && lv.hubless !== true && !look.drawnElsewhere(lv)
                     && !(look.regrowing?.waitingToRegrow === true)
            x: (lv ? lv.x - width / 2 : 0) + (look.regrowing ? look.regrowing.slideX : 0)
            y: (lv ? lv.y - height / 2 : 0) + (look.regrowing ? look.regrowing.slideY : 0)
            width: lv ? lv.hubRadius * 2 : 0
            height: width
            radius: width / 2
            // The engine says when the pointer is over a hub that leads home
            // (or back): the hub turns amber (artbook, hub-home plate). Its
            // texts and icon come from the engine too.
            readonly property bool offersHome: look.controller.hubAimed === true
            color: look.ringDrawn ? "transparent" : offersHome ? look.colors.accent : (look.shapeSpec.hub === "ring" ? "transparent" : look.colors.hub)
            // Version 1 outlines the hub in the accent while a slice is aimed;
            // version 2 keeps its own edge (Ember shows the aim with the hand).
            readonly property bool accentEdge: look.activeTheme.formatVersion < 2 && look.controller.aimedIndex >= 0
            border.color: look.ringDrawn ? "transparent" : accentEdge ? look.colors.accent : look.colors.hubEdge
            border.width: Math.max(1, look.shapeSpec.edgeWidth) * look.zoom * (accentEdge ? 1.5 : 1)
            // Blooms with the pie it belongs to.
            scale: grow * (look.regrowing ? look.regrowing.growScale : 1)
            opacity: (look.opacityFromOf("open") + (1 - look.opacityFromOf("open")) * look.hubProgress) * look.holdFade
                     * (look.regrowing ? look.regrowing.pieFade : 1)
            // What is in the hub goes with it when the pie glides: on the way
            // in (glideBy), and on from there (glideOn) as the control comes.
            Item {
                id: hubGlide
                Connections {
                    target: look
                    function onGathering(ms) {
                        hubGlide.rest();
                        glideBy.ms = ms;
                        glideBy.start();
                    }
                    function onScattering(wait, ms, share) {
                        hubGlide.rest();
                        const g = wait > 0 ? look.glideBack : look.glideIn * share ** 3;
                        hubGlide.x = look.glide.x * g;
                        hubGlide.y = look.glide.y * g;
                        glideHome.fromX = hubGlide.x;
                        glideHome.fromY = hubGlide.y;
                        glideHome.wait = wait;
                        glideHome.ms = ms;
                        glideHome.start();
                    }
                    function onMorphOver() { hubGlide.rest(); }
                }
                function rest() {
                    glideBy.stop();
                    glideOn.stop();
                    glideHome.stop();
                    x = y = hubGlideOn.x = hubGlideOn.y = 0;
                }
                ParallelAnimation {
                    id: glideBy
                    property int ms: 200
                    XAnimator { target: hubGlide; from: 0; to: look.glide.x * look.glideIn; duration: glideBy.ms; easing.type: Easing.InCubic }
                    YAnimator { target: hubGlide; from: 0; to: look.glide.y * look.glideIn; duration: glideBy.ms; easing.type: Easing.InCubic }
                }
                ParallelAnimation {
                    id: glideOn // the rest of growth(), as a curve
                    XAnimator { target: hubGlideOn; from: 0; to: look.glide.x * (1 - look.glideIn); duration: morphRing.becomeMs; easing.type: Easing.BezierSpline; easing.bezierCurve: [0.35, 0.736, 0.45, 1, 1, 1] }
                    YAnimator { target: hubGlideOn; from: 0; to: look.glide.y * (1 - look.glideIn); duration: morphRing.becomeMs; easing.type: Easing.BezierSpline; easing.bezierCurve: [0.35, 0.736, 0.45, 1, 1, 1] }
                }
                SequentialAnimation {
                    id: glideHome
                    property int wait: 180
                    property int ms: 180
                    property real fromX: 0
                    property real fromY: 0
                    PauseAnimation { duration: glideHome.wait }
                    ParallelAnimation {
                        XAnimator { target: hubGlide; from: glideHome.fromX; to: 0; duration: glideHome.ms; easing.type: Easing.OutQuart }
                        YAnimator { target: hubGlide; from: glideHome.fromY; to: 0; duration: glideHome.ms; easing.type: Easing.OutQuart }
                    }
                }
                Item {
                    id: hubGlideOn
                    width: hub.width
                    height: hub.height
            // The chosen slice's icon arrives above its name, light on the hub.
            Item {
                id: hubMark
                readonly property bool has: hubMarkIcon.valid && look.ringDrawn
                x: hub.width / 2
                y: hub.height / 2
                opacity: 0
                visible: look.ringDrawn
                ThemeIcon {
                    id: hubMarkIcon
                    objectName: "hubMark"
                    anchors.centerIn: parent
                    width: hub.width * 0.22
                    height: width
                    // Read while it is aimed, so that it is there when chosen.
                    name: look.ringDrawn ? look._morph.slice?.icon ?? "" : hand.aimedSlice?.icon ?? ""
                    app: look.ringDrawn ? look._morph.slice?.appId ?? "" : hand.aimedSlice?.appId ?? ""
                    color: look.colors.hubLabel
                }
            }
            // Moved by animators only.
            Item {
                id: hubMover
                width: hub.width
                height: hub.height
                function place(away) {
                    hubIn.stop();
                    hubOut.stop();
                    x = away ? settled.x : 0;
                    y = away ? settled.y : 0;
                    opacity = away === 2 ? 0 : 1;
                    hubSub.opacity = away ? 0 : 1;
                    hubMark.opacity = away === 1 ? 1 : 0;
                }
                /// The chosen slice's mark, seen from the hub's middle.
                readonly property point outward: {
                    const m = look._morph;
                    if (!look.ringDrawn || !m.slice)
                        return Qt.point(hub.width / 2, hub.height / 2);
                    const r = (Math.max(m.from.innerRadius, m.from.anchorRadius ?? 0) + look.shapeSpec.sliceInset * look.zoom + m.from.radius) / 2;
                    return Qt.point(hub.width / 2 + look.px(0, r, m.slice.center), hub.height / 2 + look.py(0, r, m.slice.center));
                }
                /// The name's way to its place in a whole hub, under the icon: a
                /// fan's has it in the half that shows.
                readonly property point settled: Qt.point(-hubText.dx, (hubMark.has ? 0.19 * hub.width / 2 : 0) - hubText.dy)
                readonly property point inside: Qt.point(hub.width / 2, hub.height / 2 - 0.3 * (hub.width / 2))
                Connections {
                    target: look
                    function onGathering(ms) {
                        hubMover.place(0);
                        hubIn.ms = ms;
                        hubIn.start();
                    }
                    function onScattering(wait, ms, share) {
                        hubMover.place(wait > 0 ? 2 : 1);
                        hubOut.wait = wait;
                        hubOut.ms = ms;
                        hubOut.start();
                    }
                    function onMorphOver() { hubMover.place(0); }
                }
                ParallelAnimation {
                    id: hubIn
                    property int ms: 200
                    XAnimator { target: hubMover; from: 0; to: hubMover.settled.x; duration: hubIn.ms; easing.type: Easing.InOutCubic }
                    YAnimator { target: hubMover; from: 0; to: hubMover.settled.y; duration: hubIn.ms; easing.type: Easing.InOutCubic }
                    XAnimator { target: hubMark; from: hubMover.outward.x; to: hubMover.inside.x; duration: hubIn.ms; easing.type: Easing.InOutCubic }
                    YAnimator { target: hubMark; from: hubMover.outward.y; to: hubMover.inside.y; duration: hubIn.ms; easing.type: Easing.InOutCubic }
                    OpacityAnimator { target: hubMark; from: 0; to: 1; duration: hubIn.ms; easing.type: Easing.InOutCubic }
                    OpacityAnimator { target: hubSub; from: 1; to: 0; duration: hubIn.ms / 2 }
                }
                // The control's hub comes as this goes.
                ParallelAnimation {
                    id: hubLeaves
                    OpacityAnimator { target: hubMover; from: 1; to: 0; duration: morphRing.becomeMs * 0.6; easing.type: Easing.InQuad }
                    OpacityAnimator { target: hubMark; from: 1; to: 0; duration: morphRing.becomeMs * 0.6; easing.type: Easing.InQuad }
                }
                SequentialAnimation {
                    id: hubOut
                    property int wait: 180
                    property int ms: 180
                    PauseAnimation { duration: hubOut.wait }
                    ParallelAnimation {
                        OpacityAnimator { target: hubMover; from: hubOut.wait > 0 ? 0 : 1; to: 1; duration: hubOut.ms }
                        XAnimator { target: hubMover; from: hubMover.settled.x; to: 0; duration: hubOut.ms; easing.type: Easing.InOutCubic }
                        YAnimator { target: hubMover; from: hubMover.settled.y; to: 0; duration: hubOut.ms; easing.type: Easing.InOutCubic }
                        XAnimator { target: hubMark; from: hubMover.inside.x; to: hubMover.outward.x; duration: hubOut.ms; easing.type: Easing.InOutCubic }
                        YAnimator { target: hubMark; from: hubMover.inside.y; to: hubMover.outward.y; duration: hubOut.ms; easing.type: Easing.InOutCubic }
                        OpacityAnimator { target: hubMark; from: 1; to: 0; duration: hubOut.ms; easing.type: Easing.InOutCubic }
                        OpacityAnimator { target: hubSub; from: 0; to: 1; duration: hubOut.ms }
                    }
                }
            Column {
                id: hubText
                objectName: "hubText"
                // The hub's icon and texts go with the slices' contents; its
                // disc and rim stay and fade with the pie.
                visible: !look.slicesContentHidden
                // Where the engine puts the hub's text (hubTextX/Y: the
                // visible half of a hubbed fan's hub); else the hub's center.
                readonly property real dx: hub.lv && hub.lv.hubTextX !== undefined ? hub.lv.hubTextX - hub.lv.x : 0
                readonly property real dy: hub.lv && hub.lv.hubTextY !== undefined ? hub.lv.hubTextY - hub.lv.y : 0
                anchors.centerIn: parent
                anchors.horizontalCenterOffset: dx
                anchors.verticalCenterOffset: dy
                // A fan's hub shows only its visible half: the text keeps to
                // the room there, between the screen edge and the rim (live
                // walk LW-39: "Hide delay" ran over the rim).
                readonly property real hubR: parent.width / 2
                // A corner fan's hub is cut to a quarter: the engine gives the
                // text a box inside it (hubTextWidth/Height, about two lines;
                // tick-tock-pie-engine#95, XC-1). The text keeps to it: no icon,
                // the name in the lines the box holds, the second line only if
                // there is room left.
                // Read once, safely: the level may go before these re-evaluate.
                readonly property real boxWidth: hub.lv ? (hub.lv.hubTextWidth ?? 0) : 0
                readonly property bool boxed: boxWidth > 0
                readonly property real boxHeight: boxed && hub.lv ? (hub.lv.hubTextHeight ?? 0) : Infinity
                // The room in the hub's visible part, and never wider than the
                // engine's box when it gives one.
                readonly property real visibleWidth: dx !== 0 ? 2 * Math.max(0, Math.min(Math.abs(dx), hubR - Math.abs(dx))) * 0.92
                                                   : dy !== 0 ? 2 * Math.sqrt(Math.max(0, hubR * hubR - dy * dy)) * 0.85
                                                   : parent.width * 0.8
                width: boxed ? Math.min(boxWidth, visibleWidth) : visibleWidth
                property string key: look.controller.hubLabel + "\n" + look.controller.hubDescription
                // Not while a control comes: the name stays as it was.
                onKeyChanged: if (!look.morphing && look.controller.controlState !== PieController.Waiting) hubFade.restart()
                NumberAnimation { id: hubFade; target: hubText; property: "opacity"; from: 0.25; to: 1; duration: look.ms("hubLabel", "hubLabel"); easing.type: look.easingOf("hubLabel"); easing.bezierCurve: look.curveOf("hubLabel") }
                // The aimed slice's icon, or the hub's own (Home, Back),
                // above the name wherever the icon resolves (rule 1.3;
                // maintainer, 2026-12-04). Smaller in a hubbed fan, where
                // half the hub shows.
                ThemeIcon {
                    objectName: "hubIcon"
                    anchors.horizontalCenter: parent.horizontalCenter
                    // Back is the curved arrow the controls' Back has.
                    name: look.controller.hubIcon === "go-home" ? "tt-home" : look.controller.hubIcon === "go-previous" ? "tt-ret" : look.controller.hubIcon
                    app: look.controller.hubAppId ?? ""
                    color: hub.offersHome ? look.colors.accentLabel : look.colors.hubLabel
                    visible: valid && !hubText.boxed
                    width: hub.width * (hubText.dx !== 0 || hubText.dy !== 0 ? 0.26 : 0.4); height: width
                }
                // The name shrinks first, then takes two lines; it elides
                // only when neither holds it.
                Text {
                    renderType: look.textRenderType
                    id: hubName
                    objectName: "hubName"
                    readonly property int full: Math.round(Math.max(10, 12 * look.zoom))
                    readonly property int least: Math.max(8, Math.round(full * 0.8))
                    readonly property var fit: {
                        const wide = t => nameMetrics.advanceWidth(t) / full;
                        const words = text.split(" ");
                        for (let size = full; size >= least; --size) {
                            if (wide(text) * size <= width)
                                return { size: size, lines: 1 };
                        }
                        for (let size = full; size >= least; --size) {
                            for (let i = 1; i < words.length; ++i) {
                                if (Math.max(wide(words.slice(0, i).join(" ")), wide(words.slice(i).join(" "))) * size + 1 <= width)
                                    return { size: size, lines: 2 };
                            }
                        }
                        return { size: least, lines: 2 };
                    }
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    /// The lines the corner box holds at this size (at least one).
                    readonly property int boxLines: hubText.boxed ? Math.max(1, Math.floor(hubText.boxHeight / Math.max(1, nameMetrics.height * fit.size / full))) : 99
                    maximumLineCount: Math.min(fit.lines, boxLines)
                    elide: Text.ElideRight
                    text: look.morphing && look._morph.slice ? look._morph.slice.label : look.controller.hubLabel
                    color: hub.offersHome ? look.colors.accentLabel : look.colors.hubLabel
                    font.family: look.hubFace ? look.hubFace.family : look.systemFamily
                    font.styleName: look.hubFace ? look.hubFace.style : ""
                    font.weight: look.hubFace ? look.hubFace.weight : Font.Bold
                    font.pixelSize: fit.size
                    FontMetrics {
                        id: nameMetrics
                        font.family: look.hubFace ? look.hubFace.family : look.systemFamily
                        font.styleName: look.hubFace ? look.hubFace.style : ""
                        font.weight: look.hubFace ? look.hubFace.weight : Font.Bold
                        font.pixelSize: hubName.full
                    }
                }
                // The second line fits like the first: it shrinks, then
                // takes two lines, and elides only when neither holds it.
                Text {
                    renderType: look.textRenderType
                    id: hubSub
                    objectName: "hubSub"
                    readonly property int full: Math.round(Math.max(9, 10 * look.zoom))
                    readonly property int least: Math.max(7, Math.round(full * 0.8))
                    readonly property var fit: {
                        const wide = t => subMetrics.advanceWidth(t) / full;
                        const words = text.split(" ");
                        for (let size = full; size >= least; --size) {
                            if (wide(text) * size <= width)
                                return { size: size, lines: 1 };
                        }
                        for (let size = full; size >= least; --size) {
                            for (let i = 1; i < words.length; ++i) {
                                if (Math.max(wide(words.slice(0, i).join(" ")), wide(words.slice(i).join(" "))) * size + 1 <= width)
                                    return { size: size, lines: 2 };
                            }
                        }
                        // A long line (a pull's "Release early to …") takes the
                        // lines it needs, up to four, rather than elide at 1x
                        // (controls, via the pie engine).
                        return { size: least, lines: 4 }; // a cap: it wraps to what it needs
                    }
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    // In a corner box, only in the room the name leaves.
                    readonly property int boxLines: hubText.boxed ? Math.floor((hubText.boxHeight - hubName.height) / Math.max(1, subMetrics.height * fit.size / full)) : 99
                    maximumLineCount: Math.max(1, Math.min(fit.lines, boxLines))
                    elide: Text.ElideRight
                    visible: text.length > 0 && boxLines >= 1
                    text: look.morphing && look._morph.slice ? look._morph.slice.description ?? "" : look.controller.hubDescription
                    color: look.colors.labelMuted
                    font.pixelSize: fit.size
                    font.family: look.detailFace ? look.detailFace.family : look.systemFamily
                    font.styleName: look.detailFace ? look.detailFace.style : ""
                    font.weight: look.detailFace ? look.detailFace.weight : look.systemWeight
                    FontMetrics {
                        id: subMetrics
                        font.family: look.detailFace ? look.detailFace.family : look.systemFamily
                        font.styleName: look.detailFace ? look.detailFace.style : ""
                        font.weight: look.detailFace ? look.detailFace.weight : look.systemWeight
                        font.pixelSize: hubSub.full
                    }
                }
            }
            }
                }
            }
        }

        // ---- a hubless fan's plate (rule 4.2; looks spec, "Overlay and the
        // hubless fan's plate"): the hub's text on a pill just past the rim, on
        // the fan's center line ----
        Item {
            id: plateHolder // faded by animators only, as a control comes
            Connections {
                target: look
                function onGathering(ms) {
                    plateGoes.duration = ms;
                    plateGoes.start();
                }
                function onScattering(wait, ms, share) { plateHolder.opacity = 0; }
                function onMorphOver() {
                    plateGoes.stop();
                    plateComes.stop();
                    if (plateHolder.opacity < 1 && look.controller.open && !look.controller.controlActive)
                        plateComes.start(); // back: the name once its fan is there
                    else
                        plateHolder.opacity = 1;
                }
            }
            OpacityAnimator { id: plateGoes; target: plateHolder; from: 1; to: 0 }
            OpacityAnimator { id: plateComes; target: plateHolder; from: 0; to: 1; duration: look.ms("hubLabel", "hubLabel") }
        Rectangle {
            antialiasing: true
            id: plate
            readonly property var lv: look._morph !== null ? look._morph.from : look.shown.length > 0 ? look.shown[look.shown.length - 1] : null
            readonly property bool withSub: look.controller.hubDescription.length > 0
            readonly property real z1: look.zoom
            // The hub stays upright in a rotating pull: so does its plate.
            readonly property real angle: lv ? lv.spanStart - look.turnOf(lv) + lv.span / 2 : 0
            readonly property real rim: lv ? lv.radius * (look.disc === "glass-disc" ? (look.shapeSpec.discOuter ?? 1) : 1) : 0
            readonly property real ux: Math.sin(angle * Math.PI / 180)
            readonly property real uy: -Math.cos(angle * Math.PI / 180)
            /// How far the plate reaches toward the hub along the center line.
            readonly property real reach: Math.abs(ux) * width / 2 + Math.abs(uy) * height / 2
            // A level with icons small enough for a preview keeps that much
            // room clear between its rim and the name.
            // A hollow ring's name is at the slice while one is aimed, and the
            // plate is away then.
            readonly property bool atSlice: lv !== null && lv.hollow === true && look._morph === null && look.controller.aimedIndex >= 0 && !look.controller.hubAimed
            readonly property real previewRoom: lv?.hollow !== true && levelRepeater.count > 0 && levelRepeater.itemAt(look._morph !== null ? look._morph.level : levelRepeater.count - 1)?.bubbles === true ? look.bubbleIcon + 3 * look.bubbleMargin : 0
            readonly property real distance: rim + 14 * z1 + reach + previewRoom
            objectName: "hublessPlate"
            visible: lv !== null && lv.hubless === true && lv.form !== PieController.List && !look.drawnElsewhere(lv) && look.controller.hubLabel.length > 0
            width: (Math.max(13 * look.controller.hubLabel.length, 8.6 * look.controller.hubDescription.length, 110) + 40) * z1
            height: (withSub ? 62 : 42) * z1
            radius: height / 2
            x: lv ? lv.x + ux * distance - width / 2 : 0
            y: lv ? lv.y + uy * distance - height / 2 : 0
            // The theme's surface at 90 % (Ember's is the plate's near-black;
            // a light theme's stays light under its dark label, audit
            // TH-23); outline, name and line of metadata in the theme's
            // accent and label.
            color: Qt.alpha(look.colors.surface, 0.9)
            border.color: Qt.alpha(look.colors.accent, 0.6)
            border.width: 1.5 * z1
            scale: hub.grow
            opacity: hub.opacity * shown
            property real shown: atSlice ? 0 : 1
            Behavior on shown { NumberAnimation { duration: look.ms("hubLabel", "hubLabel") } }
            Column {
                anchors.centerIn: parent
                Text {
                    renderType: look.textRenderType
                    objectName: "hublessPlateName"
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: look.morphing && look._morph.slice ? look._morph.slice.label : look.controller.hubLabel
                    color: look.colors.label
                    font.pixelSize: 22 * plate.z1
                    font.family: look.hubFace ? look.hubFace.family : look.systemFamily
                    font.styleName: look.hubFace ? look.hubFace.style : ""
                    font.weight: look.hubFace ? look.hubFace.weight : 650
                }
                Text {
                    renderType: look.textRenderType
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: plate.withSub
                    text: look.controller.hubDescription
                    color: Qt.alpha(look.colors.label, 0.7)
                    font.pixelSize: 14 * plate.z1
                    font.family: look.detailFace ? look.detailFace.family : look.systemFamily
                    font.styleName: look.detailFace ? look.detailFace.style : ""
                    font.weight: look.detailFace ? look.detailFace.weight : look.systemWeight
                }
            }
        }
        }
    }
}
