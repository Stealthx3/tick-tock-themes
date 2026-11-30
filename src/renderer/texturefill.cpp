// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "texturefill.h"

#include <QHash>
#include <QPainter>
#include <QPainterPathStroker>

namespace
{
QImage loadImage(const QUrl &url)
{
    // Shared between slices: every petal uses the same few textures.
    static QHash<QUrl, QImage> cache;
    if (const auto it = cache.constFind(url); it != cache.constEnd())
        return *it;
    QString path;
    if (url.scheme() == QLatin1String("qrc"))
        path = QLatin1Char(':') + url.path();
    else if (url.isLocalFile())
        path = url.toLocalFile();
    QImage image = path.isEmpty() ? QImage() : QImage(path);
    cache.insert(url, image);
    return image;
}

QPointF at(qreal cx, qreal cy, qreal r, qreal deg)
{
    const qreal a = qDegreesToRadians(deg - 90);
    return {cx + r * std::cos(a), cy + r * std::sin(a)};
}
} // namespace

TextureFill::TextureFill(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

QUrl TextureFill::source() const
{
    return m_source;
}

void TextureFill::setSource(const QUrl &source)
{
    if (source == m_source)
        return;
    m_source = source;
    m_image = source.isEmpty() ? QImage() : loadImage(source);
    update();
    Q_EMIT changed();
}

void TextureFill::set(qreal &field, qreal value)
{
    if (qFuzzyCompare(field, value))
        return;
    field = value;
    rebuild();
    Q_EMIT changed();
}

void TextureFill::setCenterX(qreal v)
{
    set(m_cx, v);
}
void TextureFill::setCenterY(qreal v)
{
    set(m_cy, v);
}
void TextureFill::setOuterRadius(qreal v)
{
    set(m_ro, v);
}
void TextureFill::setInnerRadius(qreal v)
{
    set(m_ri, v);
}
void TextureFill::setOuterFrom(qreal v)
{
    set(m_of, v);
}
void TextureFill::setOuterTo(qreal v)
{
    set(m_ot, v);
}
void TextureFill::setInnerFrom(qreal v)
{
    set(m_if, v);
}
void TextureFill::setInnerTo(qreal v)
{
    set(m_it, v);
}
void TextureFill::setCornerRadius(qreal v)
{
    set(m_corner, v);
}

void TextureFill::setStrength(qreal v)
{
    if (qFuzzyCompare(m_strength, v))
        return;
    m_strength = v;
    update();
    Q_EMIT changed();
}

bool TextureFill::isReady() const
{
    return !m_image.isNull() && !m_path.isEmpty();
}

void TextureFill::rebuild()
{
    QPainterPath p;
    if (m_ro > m_ri && m_ro > 0) {
        // QPainterPath angles: degrees counterclockwise from 3 o'clock.
        const QRectF outer(m_cx - m_ro, m_cy - m_ro, 2 * m_ro, 2 * m_ro);
        const QRectF inner(m_cx - m_ri, m_cy - m_ri, 2 * m_ri, 2 * m_ri);
        p.moveTo(at(m_cx, m_cy, m_ro, m_of));
        p.arcTo(outer, 90 - m_of, -(m_ot - m_of));
        if (m_ri > 0) {
            p.lineTo(at(m_cx, m_cy, m_ri, m_it));
            p.arcTo(inner, 90 - m_it, m_it - m_if);
        } else {
            p.lineTo(m_cx, m_cy);
        }
        p.closeSubpath();
        if (m_corner > 0) {
            QPainterPathStroker stroker;
            stroker.setWidth(2 * m_corner);
            stroker.setJoinStyle(Qt::RoundJoin);
            stroker.setCapStyle(Qt::RoundCap);
            p = p.united(stroker.createStroke(p)).simplified();
        }
    }
    m_path = p;
    const QRectF bounds = p.boundingRect().adjusted(-1, -1, 1, 1);
    setPosition(bounds.topLeft());
    setSize(bounds.size());
    update();
}

void TextureFill::paint(QPainter *painter)
{
    if (!isReady())
        return;
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setOpacity(qBound(0.0, m_strength, 1.0));
    // Paint in parent coordinates, and anchor the tiles to the parent so the
    // texture lies still across slices.
    painter->translate(-position());
    QBrush brush(m_image);
    painter->setPen(Qt::NoPen);
    painter->setBrush(brush);
    painter->drawPath(m_path);
}
