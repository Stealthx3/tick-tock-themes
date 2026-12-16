// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The amber piece that a chosen slice becomes in its control (MorphPiece.qml):
// from the slice as morphring.frag has it to the control's own accent part, a
// sector, or a bar it drops into. Uniforms only: nothing is built again.
#version 440
#extension GL_GOOGLE_include_directive : require
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float side;
    float px;        // one device pixel
    float clock;     // ms since the choice, as the ring's
    float gatherMs;
    float becomeAt;  // 0 the slice, 1 the control's part; even steps
    float radius;    // the pie's, and the control's
    float radiusTo;
    float hubRadius;
    float hubTo;
    float inset;
    float innerFrom; // as the ring's
    float count;
    float start;
    float span;
    float chosen;
    float gap;
    vec2 middle;
    vec2 middleTo;
    vec2 moves;      // the part of `become` in which it moves
    vec4 rest;       // the control's sector: angle, half span, inner, outer radius
    vec4 bar;        // or its bar: centre (from the control's), width, height; width 0: none
    vec3 fades;      // the part of `become` in which it fades, and to what
    vec4 accent;
};
#include "morph.glsl"
void main() {
    float gatherAt = clamp(clock / gatherMs, 0.0, 1.0);
    float goneAt = clamp(becomeAt, 0.0, 1.0);
    float gather = ease(gatherAt);
    float grow = growth(gatherAt, goneAt);
    vec2 p = qt_TexCoord0 * side - mix(middle, middleTo, grow);
    float r = length(p);
    float a = atan(p.x, -p.y) * D;

    // The slice, where the ring has it now.
    float sweep = mix(span, 360.0, grow);
    float centre = start + span * 0.5;
    float angle = centre + turn(chosen - centre) * sweep / span;
    float halfSpan = sweep / count * 0.5 - gap * 0.5 * (1.0 - gather);
    float inner = mix(innerFrom, mix(hubRadius, hubTo, grow) + inset, gather);
    float outer = mix(radius, radiusTo, grow);

    float way = ease(seg(goneAt, moves.x, moves.y));
    bool drops = bar.z > 0.0;
    float d;
    if (drops && way >= 0.5) {
        // Second half: the narrow wedge, now a bar along its radius, turns
        // level and drops into its place.
        float v = ease((way - 0.5) * 2.0);
        vec2 dir = vec2(sin(angle / D), -cos(angle / D));
        vec2 at = mix(dir * (hubTo + 15.0), bar.xy, v);
        float t = turn(angle - 90.0) * (1.0 - v) / D;
        vec2 q = p - at;
        q = vec2(cos(t) * q.x + sin(t) * q.y, -sin(t) * q.x + cos(t) * q.y);
        vec2 box = vec2(mix(22.0, bar.z, v), bar.w) * 0.5;
        float round_ = min(box.x, box.y);
        vec2 o = abs(q) - box + round_;
        d = round_ - length(max(o, 0.0)) - min(max(o.x, o.y), 0.0);
    } else {
        // A sector into a sector; for a bar, first a narrow one by the hub.
        vec4 to = drops ? vec4(angle, 4.0, hubTo + 4.0, hubTo + 26.0) : rest;
        float u = drops ? way * 2.0 : way;
        float at = angle + turn(to.x - angle) * u;
        d = min(min(r - mix(inner, to.z, u), mix(outer, to.w, u) - r), sideways(mix(halfSpan, to.y, u) - abs(turn(a - at)), r));
    }
    float strength = mix(1.0, fades.z, seg(goneAt, fades.x, fades.y));
    // Home again: the ring has it from here on, under the slice's own icon. A
    // little later than there, so that no frame is without it.
    strength *= step(-0.05, becomeAt);
    fragColor = accent * clamp(d / px + 0.5, 0.0, 1.0) * strength * qt_Opacity;
}
