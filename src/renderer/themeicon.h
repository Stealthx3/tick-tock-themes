// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A freedesktop icon by name, for slices and the hub (rule 1.13: icons
// first). `valid` is false when the icon theme has no such icon, so a look
// can fall back to the label (rule 1.14). Monochrome icons (Breeze's action
// and place icons) take the theme's label color, as Plasma recolors them from
// its color scheme; full-color icons (apps) keep their colors.

#pragma once

#include <QColor>
#include <QIcon>
#include <QQuickPaintedItem>
#include <qqmlregistration.h>

class ThemeIcon : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(bool valid READ isValid NOTIFY resolvedChanged)
    /// The icon theme name drawn: `name`, or with the "plasma" theme source
    /// the Plasma icon theme's name for a tt- glyph (iconsource.h).
    Q_PROPERTY(QString resolvedName READ resolvedName NOTIFY resolvedChanged)
    /// The color for monochrome icons; transparent leaves them as they are.
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY colorChanged)

public:
    explicit ThemeIcon(QQuickItem *parent = nullptr);

    QString name() const;
    void setName(const QString &name);
    bool isValid() const;
    QString resolvedName() const;
    QColor color() const;
    void setColor(const QColor &color);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void nameChanged();
    void resolvedChanged();
    void colorChanged();

private:
    void resolve();

    QString m_name;
    QString m_resolved;
    QIcon m_icon;
    QColor m_color = Qt::transparent;
};
