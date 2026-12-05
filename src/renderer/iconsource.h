// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Whose icons a tt- name draws (maintainer, 2026-12-04): with the Theme
// source "plasma", the Plasma icon theme's, by freedesktop and Breeze names;
// the tt- glyph only where none of them is there. With "ticktock", the glyph.

#pragma once

#include <QObject>
#include <QString>

class ThemeSettings;

class IconSource : public QObject
{
    Q_OBJECT

public:
    static IconSource *instance();

    /// The name to look up for `name`; other names than tt- are left alone.
    QString resolve(const QString &name) const;
    /// "ticktock" or "plasma"; it follows ticktockrc, and ActiveTheme sets it.
    void setSource(const QString &source);

Q_SIGNALS:
    void changed();

private:
    explicit IconSource(QObject *parent);

    ThemeSettings *m_settings;
    bool m_plasma = false;
};
