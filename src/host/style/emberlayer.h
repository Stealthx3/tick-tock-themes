// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's 8 px corners on Breeze's frames (artbook p. 104, the maintainer's
// choice of 2026-12-17): Breeze draws a control into a layer through a paint
// engine that passes everything on unchanged but Breeze's rounded rectangles
// (frame, its shadow, its focus outline: all drawRoundedRect with Breeze's
// 5 px corners), which it draws 3 px rounder. So Breeze keeps its colors,
// states and animations, and every part of the frame keeps lining up.

#pragma once

#include <QRect>

#include <functional>

class QPainter;
class QPainterPath;

namespace EmberLayer
{
// Breeze's corner radii are 4 to 5.5 px (5 at a frame's outer edge, 4.5 at a
// stroke's middle); each is drawn this much rounder: 5 becomes 8.
constexpr qreal ExtraRadius = 3;

// `path` with a rounder corner if it is one of Breeze's rounded rectangles
// (one closed figure: lines and four quarter circles of one radius); else
// `path` as it is.
QPainterPath rounder(const QPainterPath &path);

// Calls `draw` with a painter on a layer over `rect` (in `painter`'s
// coordinates), then lays the layer onto `painter`.
void paint(QPainter *painter, const QRect &rect, const std::function<void(QPainter *)> &draw);
}
