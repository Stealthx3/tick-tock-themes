// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The active Plasma style, for the "plasma" theme source (docs/plasma-theme.md;
// maintainer decisions 13, 14 and 16, 2026-12-01): its id (plasmarc
// [Theme] name), its colors and its Tick-Tock extras.
//
// Colors: the style's own `colors` file when it has one, read with
// KColorScheme exactly as KSvg reads it for plasmashell; else the application
// palette, which the KDE platform theme fills from the user's color scheme
// (as KSvg falls back to the global scheme). The extras: the style's
// `ticktock/` folder, a version 3 theme the shell reads and stock Plasma
// ignores; empty when the style has none, and Ember's values are used.
//
// It follows changes live: the palette's change event, and plasmarc through
// KConfigWatcher. Without KDE Frameworks (KConfig, KColorScheme) it knows no
// style: the application palette, no extras.

#pragma once

#include <QColor>
#include <QObject>
#include <QPalette>
#include <qqmlregistration.h>

#include <memory>

class PlasmaStyle : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    /// The active Plasma style's id ("default" is Breeze); empty without KDE Frameworks.
    Q_PROPERTY(QString name READ name NOTIFY changed)
    /// The style's Tick-Tock extras folder (holding theme.json), or empty.
    Q_PROPERTY(QString extras READ extras NOTIFY changed)
    /// Whether the colors come from the style's own colors file.
    Q_PROPERTY(bool ownColors READ ownColors NOTIFY changed)
    /// "kde" when built with KDE Frameworks (the style is read), else "palette".
    Q_PROPERTY(QString backend READ backend CONSTANT)

    Q_PROPERTY(QColor window READ window NOTIFY changed)
    Q_PROPERTY(QColor windowText READ windowText NOTIFY changed)
    Q_PROPERTY(QColor base READ base NOTIFY changed)
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    Q_PROPERTY(QColor button READ button NOTIFY changed)
    Q_PROPERTY(QColor highlight READ highlight NOTIFY changed)
    Q_PROPERTY(QColor highlightedText READ highlightedText NOTIFY changed)

public:
    explicit PlasmaStyle(QObject *parent = nullptr);
    ~PlasmaStyle() override;

    QString name() const;
    QString extras() const;
    bool ownColors() const;
    QString backend() const;
    QColor window() const;
    QColor windowText() const;
    QColor base() const;
    QColor text() const;
    QColor button() const;
    QColor highlight() const;
    QColor highlightedText() const;

    /// Reads the active style again (it is also done on every change it watches).
    Q_INVOKABLE void reload();

Q_SIGNALS:
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Private;
    std::unique_ptr<Private> d;
};
