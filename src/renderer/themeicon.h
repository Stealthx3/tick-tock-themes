// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A freedesktop icon by name, for slices and the hub (rule 1.13: icons
// first). `valid` is false when the icon theme has no such icon, so a look
// can fall back to the label (rule 1.14). Monochrome icons (Breeze's action
// and place icons) take the theme's label color, as Plasma recolors them from
// its color scheme; full-color icons (apps) keep their colors. An app the
// active theme has an icon of its own for draws that one, in the same color
// (Ember's app icons, docs/app-icons.md; iconsource.h).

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
    /// The app the icon stands for, its desktop file id (".desktop" optional),
    /// where it is known. Not needed for most: it finds the theme's icon of an
    /// app whose icon name is a common one or is shared with another app.
    Q_PROPERTY(QString app READ app WRITE setApp NOTIFY appChanged)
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
    QString app() const;
    void setApp(const QString &app);
    bool isValid() const;
    QString resolvedName() const;
    QColor color() const;
    void setColor(const QColor &color);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void nameChanged();
    void appChanged();
    void resolvedChanged();
    void colorChanged();

private:
    void resolve();

    QString m_name;
    QString m_app;
    QString m_resolved;
    bool m_glyph = false; ///< The theme's own app icon: always in one color.
    QIcon m_icon;
    QColor m_color = Qt::transparent;
};
