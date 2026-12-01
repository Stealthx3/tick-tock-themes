// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The desktop's colors for the "plasma" theme source (docs/theme-format.md,
// "Theme sources"): the application palette, which the KDE platform theme
// keeps in step with the user's color scheme and accent (kdeglobals). Unlike
// SystemPalette, it tells bindings when the palette changes (it watches the
// application's palette-change event), so the Plasma source follows a scheme
// or accent change live.

#pragma once

#include <QColor>
#include <QObject>
#include <qqmlregistration.h>

class DesktopPalette : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QColor window READ window NOTIFY changed)
    Q_PROPERTY(QColor windowText READ windowText NOTIFY changed)
    Q_PROPERTY(QColor base READ base NOTIFY changed)
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    Q_PROPERTY(QColor button READ button NOTIFY changed)
    Q_PROPERTY(QColor highlight READ highlight NOTIFY changed)
    Q_PROPERTY(QColor highlightedText READ highlightedText NOTIFY changed)

public:
    explicit DesktopPalette(QObject *parent = nullptr);

    QColor window() const;
    QColor windowText() const;
    QColor base() const;
    QColor text() const;
    QColor button() const;
    QColor highlight() const;
    QColor highlightedText() const;

Q_SIGNALS:
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
};
