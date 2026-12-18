// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "texturefill.h"

#include <QHash>
#include <QPainter>
#include <QPainterPathStroker>
#include <QTransform>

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

void TextureFill::setOutline(const QString &v)
{
    if (v == m_outline)
        return;
    m_outline = v;
    rebuild();
    Q_EMIT changed();
}
void TextureFill::setOutlineX(qreal v)
{
    set(m_ox, v);
}
void TextureFill::setOutlineY(qreal v)
{
    set(m_oy, v);
}
void TextureFill::setOutlineAngle(qreal v)
{
    set(m_oa, v);
}
void TextureFill::setOutlineScale(qreal v)
{
    set(m_os, v);
}

QPainterPath TextureFill::parseOutline(const QString &path)
{
    QPainterPath p;
    QString text = path;
    text.replace(QLatin1Char(','), QLatin1Char(' '));
    // Split letters from numbers.
    QStringList tokens;
    QString current;
    for (const QChar ch : text) {
        if (ch.isLetter() || ch.isSpace()) {
            if (!current.isEmpty())
                tokens << current;
            current.clear();
            if (ch.isLetter())
                tokens << QString(ch);
        } else if ((ch == QLatin1Char('-') || ch == QLatin1Char('+')) && !current.isEmpty()) {
            tokens << current;
            current = ch;
        } else {
            current += ch;
        }
    }
    if (!current.isEmpty())
        tokens << current;
    QChar command;
    QList<qreal> numbers;
    auto flush = [&]() -> bool {
        const int need = command == QLatin1Char('M') || command == QLatin1Char('L') ? 2 : command == QLatin1Char('C') ? 6 : command == QLatin1Char('Q') ? 4 : 0;
        if (need == 0)
            return numbers.isEmpty();
        if (numbers.isEmpty() || numbers.size() % need != 0)
            return false;
        for (qsizetype i = 0; i < numbers.size(); i += need) {
            const qreal *n = numbers.constData() + i;
            if (command == QLatin1Char('M') && i == 0)
                p.moveTo(n[0], n[1]);
            else if (command == QLatin1Char('M') || command == QLatin1Char('L'))
                p.lineTo(n[0], n[1]);
            else if (command == QLatin1Char('C'))
                p.cubicTo(n[0], n[1], n[2], n[3], n[4], n[5]);
            else
                p.quadTo(n[0], n[1], n[2], n[3]);
        }
        return true;
    };
    for (const QString &t : tokens) {
        if (t.size() == 1 && t.at(0).isLetter()) {
            if (!command.isNull() && !flush())
                return {};
            command = t.at(0);
            numbers.clear();
            if (command == QLatin1Char('Z'))
                p.closeSubpath();
            else if (command != QLatin1Char('M') && command != QLatin1Char('L') && command != QLatin1Char('C') && command != QLatin1Char('Q'))
                return {};
            continue;
        }
        bool ok = false;
        const qreal v = t.toDouble(&ok);
        if (!ok || command.isNull())
            return {};
        numbers << v;
    }
    if (!command.isNull() && !flush())
        return {};
    return p;
}

bool TextureFill::isReady() const
{
    return !m_image.isNull() && !m_path.isEmpty();
}

void TextureFill::rebuild()
{
    // Out of sight (every fill of a theme without grain), the sector is made
    // when it shows: a settled zoom changes a dozen of its values.
    if (!isVisible()) {
        m_stale = true;
        return;
    }
    m_stale = false;
    QPainterPath p;
    if (!m_outline.isEmpty()) {
        QTransform t;
        t.translate(m_ox, m_oy);
        t.rotate(m_oa);
        t.scale(m_os, m_os);
        p = t.map(parseOutline(m_outline));
    } else if (m_ro > m_ri && m_ro > 0) {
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

void TextureFill::itemChange(ItemChange change, const ItemChangeData &data)
{
    QQuickPaintedItem::itemChange(change, data);
    if (change == ItemVisibleHasChanged && data.boolValue) {
        if (m_stale)
            rebuild();
        else
            update();
    }
}

QSGNode *TextureFill::updatePaintNode(QSGNode *old, UpdatePaintNodeData *data)
{
    // QQuickPaintedItem makes and clears an image of the item's size before
    // it asks paint(), on the render thread while the GUI thread waits, also
    // for an item out of sight (Qt only leaves its node out). Every slice has
    // a fill, hidden in Ember, and a settled zoom resizes them all: on the
    // Dell that held the settle frame back 10 to 25 ms, more the larger the
    // pie, so zooming in hitched more than zooming out (2026-12-17).
    // Drawn again as it shows (itemChange).
    if (!isVisible())
        return old;
    return QQuickPaintedItem::updatePaintNode(old, data);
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
