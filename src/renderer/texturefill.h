// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A theme's surface texture over one slice: the texture image, tiled, inside
// an annular sector with rounded corners. Painted with QPainter, so it draws
// the same on every Qt Quick backend (ShapePath.fillItem drew nothing in the
// lab, on the software backend nor on OpenGL). The item places and sizes
// itself around the sector; do not bind its geometry.
//
// Angles are degrees clockwise from 12 o'clock; positions are in the parent
// item's coordinates. The outer and inner arcs take their own angles, so a
// look can inset each edge by a constant width (a straight gap between slices).

#pragma once

#include <QImage>
#include <QPainterPath>
#include <QQuickPaintedItem>
#include <QUrl>
#include <qqmlregistration.h>

class TextureFill : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY changed)
    Q_PROPERTY(qreal centerX MEMBER m_cx WRITE setCenterX NOTIFY changed)
    Q_PROPERTY(qreal centerY MEMBER m_cy WRITE setCenterY NOTIFY changed)
    Q_PROPERTY(qreal outerRadius MEMBER m_ro WRITE setOuterRadius NOTIFY changed)
    Q_PROPERTY(qreal innerRadius MEMBER m_ri WRITE setInnerRadius NOTIFY changed)
    Q_PROPERTY(qreal outerFrom MEMBER m_of WRITE setOuterFrom NOTIFY changed)
    Q_PROPERTY(qreal outerTo MEMBER m_ot WRITE setOuterTo NOTIFY changed)
    Q_PROPERTY(qreal innerFrom MEMBER m_if WRITE setInnerFrom NOTIFY changed)
    Q_PROPERTY(qreal innerTo MEMBER m_it WRITE setInnerTo NOTIFY changed)
    /// Rounds the corners: the sector grows by this much on every side.
    Q_PROPERTY(qreal cornerRadius MEMBER m_corner WRITE setCornerRadius NOTIFY changed)
    /// Instead of the sector: a slice outline (theme format version 2,
    /// `shape.outline`), absolute M, L, C, Q and Z commands, drawn at
    /// (outlineX, outlineY), turned so its up points `outlineAngle` degrees
    /// clockwise from 12 o'clock, and scaled by `outlineScale`.
    Q_PROPERTY(QString outline MEMBER m_outline WRITE setOutline NOTIFY changed)
    Q_PROPERTY(qreal outlineX MEMBER m_ox WRITE setOutlineX NOTIFY changed)
    Q_PROPERTY(qreal outlineY MEMBER m_oy WRITE setOutlineY NOTIFY changed)
    Q_PROPERTY(qreal outlineAngle MEMBER m_oa WRITE setOutlineAngle NOTIFY changed)
    Q_PROPERTY(qreal outlineScale MEMBER m_os WRITE setOutlineScale NOTIFY changed)
    /// Strength of the texture, 0 to 1.
    Q_PROPERTY(qreal strength MEMBER m_strength WRITE setStrength NOTIFY changed)
    /// True when the texture actually drew something (a loaded image and a sector).
    Q_PROPERTY(bool ready READ isReady NOTIFY changed)

public:
    explicit TextureFill(QQuickItem *parent = nullptr);

    QUrl source() const;
    void setSource(const QUrl &source);
    void setCenterX(qreal v);
    void setCenterY(qreal v);
    void setOuterRadius(qreal v);
    void setInnerRadius(qreal v);
    void setOuterFrom(qreal v);
    void setOuterTo(qreal v);
    void setInnerFrom(qreal v);
    void setInnerTo(qreal v);
    void setCornerRadius(qreal v);
    void setStrength(qreal v);
    void setOutline(const QString &v);
    void setOutlineX(qreal v);
    void setOutlineY(qreal v);
    void setOutlineAngle(qreal v);
    void setOutlineScale(qreal v);
    /// Parses an outline path (absolute M, L, C, Q, Z); empty when it is not one.
    static QPainterPath parseOutline(const QString &path);
    bool isReady() const;

    void paint(QPainter *painter) override;

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *data) override;
    void itemChange(ItemChange change, const ItemChangeData &data) override;

Q_SIGNALS:
    void changed();

private:
    void set(qreal &field, qreal value);
    void rebuild();

    QUrl m_source;
    QImage m_image;
    QString m_outline;
    qreal m_ox = 0, m_oy = 0, m_oa = 0, m_os = 1;
    qreal m_cx = 0, m_cy = 0, m_ro = 0, m_ri = 0, m_of = 0, m_ot = 0, m_if = 0, m_it = 0, m_corner = 0, m_strength = 1;
    QPainterPath m_path; ///< In parent coordinates.
    bool m_stale = false; ///< Changed while out of sight: made when it shows.
};
