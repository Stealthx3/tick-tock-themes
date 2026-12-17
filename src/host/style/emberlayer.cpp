// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "emberlayer.h"

#include <QImage>
#include <QPaintEngine>
#include <QPainter>
#include <QPainterPath>

#include <cmath>

namespace EmberLayer
{
namespace
{
// Passes every call on to a painter on `target`, the rounded rectangles
// rounder. The painter drawing into it keeps the device's own scale (its
// transform includes the device pixel ratio), so the target, an image of the
// same size and ratio, is painted with that scale taken back out.
class RoundingEngine : public QPaintEngine
{
public:
    explicit RoundingEngine(QImage *target)
        : QPaintEngine(QPaintEngine::AllFeatures)
        , m_target(target)
    {
    }

    bool begin(QPaintDevice *) override
    {
        return m_painter.begin(m_target);
    }
    bool end() override
    {
        return m_painter.end();
    }
    Type type() const override
    {
        return QPaintEngine::User;
    }

    void updateState(const QPaintEngineState &state) override
    {
        const auto flags = state.state();
        if (flags & DirtyTransform) {
            const qreal ratio = m_target->devicePixelRatio();
            m_painter.setTransform(state.transform() * QTransform::fromScale(1 / ratio, 1 / ratio));
        }
        if (flags & DirtyPen) {
            m_painter.setPen(state.pen());
        }
        if (flags & DirtyBrush) {
            m_painter.setBrush(state.brush());
        }
        if (flags & DirtyBrushOrigin) {
            m_painter.setBrushOrigin(state.brushOrigin());
        }
        if (flags & DirtyBackground) {
            m_painter.setBackground(state.backgroundBrush());
        }
        if (flags & DirtyBackgroundMode) {
            m_painter.setBackgroundMode(state.backgroundMode());
        }
        if (flags & DirtyFont) {
            m_painter.setFont(state.font());
        }
        if (flags & DirtyHints) {
            m_painter.setRenderHints(state.renderHints());
        }
        if (flags & DirtyCompositionMode) {
            m_painter.setCompositionMode(state.compositionMode());
        }
        if (flags & DirtyOpacity) {
            m_painter.setOpacity(state.opacity());
        }
        if (flags & DirtyClipPath) {
            m_painter.setClipPath(state.clipPath(), state.clipOperation());
        }
        if (flags & DirtyClipRegion) {
            m_painter.setClipRegion(state.clipRegion(), state.clipOperation());
        }
        if (flags & DirtyClipEnabled) {
            m_painter.setClipping(state.isClipEnabled());
        }
    }

    void drawPath(const QPainterPath &path) override
    {
        m_painter.drawPath(rounder(path));
    }
    void drawPolygon(const QPointF *points, int count, PolygonDrawMode mode) override
    {
        switch (mode) {
        case PolylineMode:
            m_painter.drawPolyline(points, count);
            break;
        case ConvexMode:
            m_painter.drawConvexPolygon(points, count);
            break;
        case OddEvenMode:
            m_painter.drawPolygon(points, count, Qt::OddEvenFill);
            break;
        case WindingMode:
            m_painter.drawPolygon(points, count, Qt::WindingFill);
            break;
        }
    }
    void drawPolygon(const QPoint *points, int count, PolygonDrawMode mode) override
    {
        QPolygonF polygon;
        polygon.reserve(count);
        for (int i = 0; i < count; ++i) {
            polygon.append(points[i]);
        }
        drawPolygon(polygon.constData(), count, mode);
    }
    void drawRects(const QRectF *rects, int count) override
    {
        m_painter.drawRects(rects, count);
    }
    void drawRects(const QRect *rects, int count) override
    {
        m_painter.drawRects(rects, count);
    }
    void drawLines(const QLineF *lines, int count) override
    {
        m_painter.drawLines(lines, count);
    }
    void drawLines(const QLine *lines, int count) override
    {
        m_painter.drawLines(lines, count);
    }
    void drawEllipse(const QRectF &rect) override
    {
        m_painter.drawEllipse(rect);
    }
    void drawEllipse(const QRect &rect) override
    {
        m_painter.drawEllipse(rect);
    }
    void drawPoints(const QPointF *points, int count) override
    {
        m_painter.drawPoints(points, count);
    }
    void drawPoints(const QPoint *points, int count) override
    {
        m_painter.drawPoints(points, count);
    }
    void drawPixmap(const QRectF &rect, const QPixmap &pixmap, const QRectF &source) override
    {
        m_painter.drawPixmap(rect, pixmap, source);
    }
    void drawTiledPixmap(const QRectF &rect, const QPixmap &pixmap, const QPointF &offset) override
    {
        m_painter.drawTiledPixmap(rect, pixmap, offset);
    }
    void drawImage(const QRectF &rect, const QImage &image, const QRectF &source, Qt::ImageConversionFlags flags) override
    {
        m_painter.drawImage(rect, image, source, flags);
    }
    void drawTextItem(const QPointF &point, const QTextItem &item) override
    {
        m_painter.drawTextItem(point, item);
    }

private:
    QImage *m_target;
    QPainter m_painter;
};

// The device Breeze paints on: an image's size and pixel ratio (so icons are
// drawn sharp), painted through the rounding engine.
class LayerDevice : public QImage
{
public:
    LayerDevice(const QSize &size, qreal ratio, QImage *target)
        : QImage(size, QImage::Format_ARGB32_Premultiplied)
        , m_engine(target)
    {
        setDevicePixelRatio(ratio);
    }
    QPaintEngine *paintEngine() const override
    {
        return &m_engine;
    }

private:
    mutable RoundingEngine m_engine;
};
}

QPainterPath rounder(const QPainterPath &path)
{
    const int count = path.elementCount();
    if (count < 12 || count > 40 || path.elementAt(0).type != QPainterPath::MoveToElement) {
        return path;
    }
    int curves = 0;
    qreal radius = -1;
    for (int i = 1; i < count; ++i) {
        const QPainterPath::Element element = path.elementAt(i);
        if (element.type == QPainterPath::MoveToElement) {
            return path; // more than one figure
        }
        if (element.type != QPainterPath::CurveToElement) {
            continue;
        }
        if (i + 2 >= count) {
            return path;
        }
        const QPointF start = path.elementAt(i - 1);
        const QPointF end = path.elementAt(i + 2);
        const qreal dx = std::abs(end.x() - start.x());
        const qreal dy = std::abs(end.y() - start.y());
        if (std::abs(dx - dy) > 0.01 || (radius >= 0 && std::abs(dx - radius) > 0.01)) {
            return path; // not a quarter circle, or another radius
        }
        radius = dx;
        ++curves;
        i += 2;
    }
    if (curves != 4 || radius < 3.5 || radius > 5.5) {
        return path;
    }
    const QRectF bounds = path.boundingRect();
    const qreal rounder = std::min(radius + ExtraRadius, std::min(bounds.width(), bounds.height()) / 2);
    QPainterPath result;
    result.setFillRule(path.fillRule());
    result.addRoundedRect(bounds, rounder, rounder);
    return result;
}

void paint(QPainter *painter, const QRect &rect, const std::function<void(QPainter *)> &draw)
{
    if (rect.isEmpty()) {
        return;
    }
    // Sharp at the painter's own scale (the device's pixel ratio and any
    // scaling transform, as Qt Quick's style items have).
    const QTransform transform = painter->transform();
    const qreal scale = std::max(std::hypot(transform.m11(), transform.m12()), std::hypot(transform.m21(), transform.m22()));
    // The device actually painted on (a widget's painter may be redirected to
    // a backing store or an image of another ratio).
    const QPaintDevice *device = painter->paintEngine() && painter->paintEngine()->paintDevice() ? painter->paintEngine()->paintDevice() : painter->device();
    const qreal ratio = (device ? device->devicePixelRatio() : 1.0) * std::max<qreal>(scale, 1.0);
    const QSize pixels = (QSizeF(rect.size()) * ratio).toSize().expandedTo(QSize(1, 1));

    QImage layer(pixels, QImage::Format_ARGB32_Premultiplied);
    layer.setDevicePixelRatio(ratio);
    layer.fill(Qt::transparent);
    {
        LayerDevice device(pixels, ratio, &layer);
        QPainter layerPainter(&device);
        layerPainter.setFont(painter->font());
        layerPainter.setPen(painter->pen());
        layerPainter.setBrush(painter->brush());
        layerPainter.setRenderHints(painter->renderHints());
        layerPainter.setLayoutDirection(painter->layoutDirection());
        layerPainter.translate(-rect.topLeft());
        draw(&layerPainter);
    }
    painter->drawImage(QRectF(rect), layer);
}
}
