// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// What the morph's two shaders share, so that the piece a control draws
// (morphpiece.frag) lies exactly where the ring (morphring.frag) had it.
// Angles are degrees clockwise from 12 o'clock, lengths logical pixels.

const float D = 57.29577951;
float ease(float t) { return t < 0.5 ? 4.0 * t * t * t : 1.0 - pow(2.0 - 2.0 * t, 3.0) * 0.5; } // in-out cubic
float seg(float t, float a, float b) { return clamp((t - a) / (b - a), 0.0, 1.0); }
float turn(float a) { return a - 360.0 * floor((a + 180.0) / 360.0); } // to -180..180
// A fan opens to the full circle, and a pie glides to the control's place and
// size, over both parts of the motion.
float growth(float gatherAt, float becomeAt) { return ease(gatherAt * 0.45 + becomeAt * 0.55); }
// The distance inside the two sides of a wedge `left` degrees within them.
float sideways(float left, float r) { return sin(min(90.0, max(-90.0, left)) / D) * r; }
