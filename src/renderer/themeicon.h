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
//
// Finding an icon's file and drawing it takes milliseconds, so a new size does
// not wait for it: the icon shows the picture it has, scaled, and is drawn at
// the new size once the size has stood still for a moment. Icons that wait
// together are drawn one by one between frames and change in the same frame.

#pragma once

#include <QColor>
#include <QIcon>
#include <QImage>
#include <QQuickItem>
#include <qqmlregistration.h>

class ThemeIcon : public QQuickItem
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
    ~ThemeIcon() override;

    QString name() const;
    void setName(const QString &name);
    QString app() const;
    void setApp(const QString &app);
    bool isValid() const;
    QString resolvedName() const;
    QColor color() const;
    void setColor(const QColor &color);

    /// What it shows now, in its color; null without an icon.
    Q_INVOKABLE QImage picture();

Q_SIGNALS:
    void nameChanged();
    void appChanged();
    void resolvedChanged();
    void colorChanged();

protected:
    void geometryChange(const QRectF &now, const QRectF &before) override;
    void itemChange(ItemChange change, const ItemChangeData &data) override;
    void updatePolish() override;
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *data) override;

private:
    friend class IconPictures;
    /// The icon as its file has it, at `side` by `side` pixels.
    struct Picture {
        QImage image;
        int side = 0;
        bool mono = false; ///< Drawn in one color, `color`.
    };
    void resolve();
    /// The side to draw at now, in the item's units, and in pixels.
    int side() const;
    int pixels() const;
    Picture draw() const;
    /// Whether the picture there is will do until the new one is drawn.
    bool hasStandIn() const;
    /// Another picture, or another color for it.
    void changed();

    QString m_name;
    QString m_app;
    QString m_resolved;
    bool m_glyph = false; ///< The theme's own app icon: always in one color.
    QIcon m_icon;
    Picture m_picture;
    Picture m_next; ///< At the new size, until those of the other icons are there.
    QColor m_color = Qt::transparent;
    bool m_changed = true; ///< The node does not have the picture yet.
};
