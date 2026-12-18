// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Whose icons a tt- name draws (maintainer, 2026-12-04): with the Theme
// source "plasma", the Plasma icon theme's, by freedesktop and Breeze names;
// the tt- glyph only where none of them is there. With "ticktock", the glyph,
// also for a freedesktop name Ember's icon theme draws a glyph for (edit-cut:
// tt-cut; icons/freedesktop.txt, docs/icons.md).
//
// And whether apps get the active theme's own icons (appicons.h; maintainer,
// 2026-12-16): ticktockrc [Theme] AppIcons=false turns them off, and every app
// shows the icon it came with, also where Ember's icon theme is Plasma's.

#pragma once

#include <QObject>
#include <QString>

class AppIcons;
class ThemeSettings;

class IconSource : public QObject
{
    Q_OBJECT

public:
    static IconSource *instance();

    /// The name to look up for `name`: a tt- glyph's stand-in with the "plasma"
    /// source, a freedesktop name's tt- glyph with "ticktock" (not with `names`
    /// false: an app's icon is the app's); others as they are.
    QString resolve(const QString &name, bool names = true) const;
    /// "ticktock" or "plasma"; it follows ticktockrc, and ActiveTheme sets it.
    void setSource(const QString &source);

    /// The icon theme with the active theme's app icons; empty for none.
    void setAppTheme(const QString &iconTheme);
    /// AppIcons::glyph and AppIcons::ownIcon, as the settings allow.
    QString appGlyph(const QString &name, const QString &app = QString()) const;
    QString ownIcon(const QString &name) const;

Q_SIGNALS:
    /// What a name draws may have changed: the theme source, the app icons, or
    /// the desktop's icon theme.
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit IconSource(QObject *parent);

    ThemeSettings *m_settings;
    bool m_plasma = false;

    bool m_appIcons = true;
    AppIcons *m_apps;
    QString m_iconTheme; ///< The desktop's icon theme, QIcon::themeName().
};
