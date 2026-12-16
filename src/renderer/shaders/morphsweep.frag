// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A control's drawing uncovered both ways round from the slice it was opened
// from (MorphSweep.qml): a picture of it and a mask. Uniforms only.
#version 440
#extension GL_GOOGLE_include_directive : require
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float side;      // the item's width and height
    float px;        // one device pixel
    float becomeAt;  // 0 the slice, 1 the control; even steps
    float angle;     // the slice's middle
    float halfFrom;  // half its span
    vec2 opens;      // the part in which the edges run round
    vec2 begins;     // when a place at the slice (x) and opposite it (y) begins to show,
    vec2 ends;       // and when it is all there
    vec2 grows;      // it grows from the first radius in to the second; 0: no
    float hole;      // nothing nearer the centre
    vec2 middle;
};
layout(binding = 1) uniform sampler2D source;
#include "morph.glsl"
void main() {
    float at = clamp(becomeAt, 0.0, 1.0);
    vec2 p = qt_TexCoord0 * side - middle;
    float r = length(p);
    float away = abs(turn(atan(p.x, -p.y) * D - angle));
    float wide = mix(halfFrom, 180.0, ease(seg(at, opens.x, opens.y)));
    float shown = wide > 179.9 ? 1.0 : clamp(sideways(wide - away, r) / px + 0.5, 0.0, 1.0);
    float there = seg(at, mix(begins.x, begins.y, away / 180.0), mix(ends.x, ends.y, away / 180.0));
    there = 1.0 - pow(1.0 - there, 3.0); // out-cubic
    if (grows.x > 0.0)
        shown *= clamp((r - mix(grows.x, grows.y, there)) / px + 0.5, 0.0, 1.0);
    if (hole > 0.0)
        shown *= clamp((r - hole) / px + 0.5, 0.0, 1.0);
    fragColor = texture(source, qt_TexCoord0) * shown * there * qt_Opacity;
}
