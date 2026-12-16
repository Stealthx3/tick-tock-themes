// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Whose icons a tt- name draws (maintainer, 2026-12-04): with the Theme
// source "plasma", the Plasma icon theme's, by freedesktop and Breeze names;
// the tt- glyph only where none of them is there. With "ticktock", the glyph.
//
// And which icon an app gets (maintainer, 2026-12-16): the active theme's own,
// from the icon theme its `icons.apps` names, whatever Plasma's icon theme is.
// ticktockrc [Theme] AppIcons=false turns that off: every app shows the icon it
// came with, also where Ember's icon theme is Plasma's.

#pragma once

#include <QDeadlineTimer>
#include <QHash>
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

    /// The icon theme with the active theme's app icons; empty for none.
    void setAppTheme(const QString &iconTheme);
    /// The theme's own icon for an app: a file to draw in one color, or empty.
    /// `name` is the app's icon as its desktop file gives it, a name or a path.
    /// `app`, its desktop file id where the caller knows it, finds the apps
    /// whose icon name says nothing (a generic one, or one several apps share).
    QString appGlyph(const QString &name, const QString &app = QString()) const;
    /// The icon an app came with, as a file, where the plain name would give
    /// the theme's own: AppIcons is off and Ember's icon theme is Plasma's.
    QString ownIcon(const QString &name) const;

Q_SIGNALS:
    void changed();

private:
    explicit IconSource(QObject *parent);

    ThemeSettings *m_settings;
    bool m_plasma = false;

    QString glyphFile(const QString &name) const;
    QString nameForPath(const QString &path) const;
    bool m_appIcons = true;
    QString m_appTheme;
    QString m_glyphs; ///< The app icons' folder; empty when not installed.
    /// Icon files to the apps that name them (Icon= with a path).
    mutable QHash<QString, QString> m_paths;
    mutable QDeadlineTimer m_pathsStale;
};
