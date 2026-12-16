// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The glass pie as one picture, for the morph from a pie to a control
// (MorphRing.qml): shadow, disc, rim, ticks, the slices with their gaps, the
// chosen slice and the hub, drawn from uniforms alone. At gather 0 it is the
// pie as ThemedLook draws it; at 1 the gaps are closed and it is one ring.
// Every step of the motion is a uniform, so the render thread can play it by
// itself (UniformAnimator) and nothing is built again.
//
// Angles are degrees clockwise from 12 o'clock, lengths logical pixels.
#version 440
#extension GL_GOOGLE_include_directive : require
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float side;      // the item's width and height
    float px;        // one device pixel
    float radius;    // the slices' outer radius
    float radiusTo;  // the control's
    float hubRadius;
    float hubTo;
    float inset;     // from the hub to the slices
    float outer;     // the disc's radius, as a share of radius
    float unit;      // the theme's pixel at this zoom
    float innerFrom; // where the slices start: hubRadius + inset, or a fan's under a widget
    float holeFrom;  // the disc's own opening at first (a fan with no hub), else 0
    float hubFrom;   // 1 when the pie has a hub, 0 when one comes with the gather
    float count;     // slices
    float start;     // the first one's edge
    float span;      // 360, or a fan's
    float chosen;    // the chosen slice's middle
    float gap;       // between slices, degrees
    float glass;     // the disc's opacity
    float edge;      // the rim's width
    float ticks;     // minor ticks round the clock
    float clock;     // ms since the choice: the gather, then the light, run on it
    float gatherMs;
    float roundMs;   // the light's way from the chosen slice to the far side
    float holds;     // 1 going to the control, 0 on the way back: no light
    float becomeAt;  // 0 the ring, 1 gone into the control; even steps, eased here
    float leaves;    // 1: the disc and ticks go too (a control with no tick ring round it)
    float amber;     // 1 draws the chosen slice; 0 once the control's MorphPiece does,
                     // until that is home again: becomeAt below 0, on the way back only
    vec4 band;       // minor ticks from, to; boundary ticks from, to
    vec4 widths;     // minor, boundary tick width; hub edge width; slice edge width
    vec4 shade;      // shadow size, blur, offsetY (shares of radius); 0
    vec2 middle;     // the pie's centre in the item
    vec2 middleTo;   // the control's
    vec4 surface;
    vec4 surfaceEdge;
    vec4 fill;
    vec4 fillEdge;
    vec4 danger;
    mat4 tones;      // per slice, at rest: 0 plain, 1 on (a switch), 2 danger, 3 a gap
    mat4 strengths;  // per slice: its opacity (dimmed ones less)
    vec4 accent;
    vec4 tick;
    vec4 tickMinor;
    vec4 hub;
    vec4 hubEdge;
    vec4 shadow;
    vec4 glow;
};
#include "morph.glsl"
// Coverage of the inside of an edge, d pixels in.
float in_(float d) { return clamp(d / px + 0.5, 0.0, 1.0); }
float stroke(float d, float w) { return clamp((w * 0.5 - abs(d)) / px + 0.5, 0.0, 1.0) * min(1.0, w / px); }
// The colours come premultiplied, as Qt hands them over.
vec4 over(vec4 under, vec4 c, float a) { c *= a; return c + under * (1.0 - c.a); }
// Entry n of sixteen. By loops, since the oldest shading language allows no
// other index into a uniform.
float entry(mat4 m, float n) {
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            if (abs(float(i * 4 + j) - n) < 0.5)
                return m[i][j];
    return 0.0;
}
void main() {
    float gatherAt = clamp(clock / gatherMs, 0.0, 1.0);
    float goneAt = clamp(becomeAt, 0.0, 1.0);
    float gather = ease(gatherAt);
    float become = ease(goneAt);
    float grow = growth(gatherAt, goneAt);
    vec2 p = qt_TexCoord0 * side - mix(middle, middleTo, grow);
    float r = length(p);
    float a = atan(p.x, -p.y) * D;
    float R = mix(radius, radiusTo, grow);
    float H = mix(hubRadius, hubTo, grow);
    float sweep = mix(span, 360.0, grow);
    float centre = start + span * 0.5;
    float from = centre - sweep * 0.5;
    float k = sweep / span; // a fan's slices widen as it opens
    float disc = R * outer;
    float rel = turn(a - centre);
    bool whole = sweep > 359.9;
    // Inside the fan: the distance to its nearer straight side.
    float side_ = whole ? 1e4 : sideways(sweep * 0.5 - abs(rel), r);
    float fan = in_(side_);
    vec4 c = vec4(0.0);

    // The shadow, under whole pies only, going as the control comes.
    if (span > 359.9 && shade.x > 0.0) {
        float far = (shade.x + shade.y) * R;
        float near = (shade.x - shade.y) * R;
        float q = length(p - vec2(0.0, shade.z * R));
        c = shadow * (1.0 - clamp((q - near) / (far - near), 0.0, 1.0)) * (1.0 - become);
    }
    // The disc and its rim.
    float hole = holeFrom * (1.0 - gather);
    float there = 1.0 - leaves * seg(goneAt, 0.4, 1.0);
    c = over(c, surface, glass * in_(disc - r) * (hole > 0.0 ? in_(r - hole) : 1.0) * fan * there);
    c = over(c, surfaceEdge, stroke(r - disc, edge) * fan * there);

    // The ticks. The boundary ones settle into the clock's as the gaps close.
    float step_ = sweep / count;
    float inSlice = mod(a - from, 360.0);
    float nearest = floor(inSlice / step_ + 0.5);
    float bound = from + nearest * step_;
    float db = turn(a - bound);
    bool bounds = whole || (inSlice <= sweep + 180.0 / count && nearest <= count);
    float tstep = 360.0 / ticks;
    float minor = floor(a / tstep + 0.5) * tstep;
    float dm = turn(a - minor);
    float mw = stroke(sin(dm / D) * r, widths.x) * in_(r - R - band.x * unit + widths.x * 0.5) * in_(R + band.y * unit - r + widths.x * 0.5);
    float beside = abs(turn(minor - bound)) < tstep * 0.5 - 0.001 && bounds ? gather : 1.0;
    float inFan = whole ? 1.0 : step(abs(turn(minor - centre)), sweep * 0.5 + 0.001);
    // The light: both ways round from the chosen slice, once the gather is over.
    float light = clock / roundMs * 180.0;
    float waiting = holds * clamp((clock - gatherMs) / 60.0, 0.0, 1.0) * max(0.0, 1.0 - goneAt * 4.0);
    float way = abs(turn(minor - chosen));
    float lit = max(0.0, 1.0 - mod(light - way, 180.0) / 46.0) * waiting * inFan;
    c = over(c, mix(tickMinor, glow, lit), mw * max(beside, lit) * inFan * there);
    if (bounds)
        c = over(c, tick, stroke(sin(db / D) * r, widths.y) * in_(r - R - band.z * unit + widths.y * 0.5) * in_(R + band.w * unit - r + widths.y * 0.5) * (1.0 - gather));

    // The slices: a band cut by the gaps, which close.
    float r0 = mix(innerFrom, H + inset, gather);
    float ringIn = min(r - r0, R - r);
    float half_ = gap * 0.5 * (1.0 - gather);
    float cut = abs(db) - half_;
    float toCut = gather < 1.0 ? sideways(cut, r) : 1e4;
    float body = min(ringIn, min(toCut, whole ? 1e4 : side_));
    float ring = in_(body);
    float mine = step_ * 0.5 - abs(turn(a - (centre + turn(chosen - centre) * k)));
    float rest = 1.0 - become;
    // Every slice at rest, the chosen one too, under its amber as in the look.
    float n = min(count - 1.0, floor(inSlice / step_));
    float tone = entry(tones, n);
    vec4 own_ = tone > 2.5 ? vec4(0.0) : tone > 1.5 ? danger : tone > 0.5 ? accent : fill;
    float strength = tone > 2.5 ? 0.0 : entry(strengths, n);
    c = over(c, mix(own_ * strength, fill, gather), ring * rest);
    c = over(c, fillEdge, stroke(body, widths.w) * strength * (1.0 - gather) * rest);
    // The chosen slice keeps its own sides while the others join.
    float own = in_(min(ringIn, sideways(mine - gap * 0.5 * (1.0 - gather), r)));
    c = over(c, accent, own * max(amber, step(becomeAt, -0.001)));

    // The hub.
    float hubIn = mix(hubFrom, 1.0, gather) * rest;
    c = over(c, hub, in_(H - widths.z - r) * hubIn); // no fill under its edge, as Rectangle draws it
    c = over(c, hubEdge, stroke(r - H + widths.z * 0.5, widths.z) * hubIn);
    fragColor = c * qt_Opacity;
}
