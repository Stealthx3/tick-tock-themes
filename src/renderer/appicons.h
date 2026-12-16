// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A theme's own icons for apps (theme format, `icons.apps`; docs/app-icons.md),
// from the icon theme it names, whatever Plasma's icon theme is:
//   <icon theme>/apps/scalable/<name>.svg   an app with a drawing of its own
//   <icon theme>/kinds/<kind>.svg           a kind of app (the browser, ...)
// An app's own drawing is always its. A kind's goes to the person's default app
// of that kind (maintainer, 2026-12-16); the others of the kind keep the icon
// they came with. Every installed folder of the icon theme counts, the
// person's (~/.local/share/icons/<icon theme>) first, so anyone can add some.

#pragma once

#include <QDeadlineTimer>
#include <QHash>
#include <QObject>
#include <QStringList>

class DefaultApps;

class AppIcons : public QObject
{
    Q_OBJECT

public:
    explicit AppIcons(QObject *parent = nullptr);

    /// The icon theme to take them from; empty for none.
    void setTheme(const QString &iconTheme);
    QString theme() const;

    /// The theme's icon for an app, as a file, or empty. `name` is the app's
    /// icon as its desktop file gives it, a name or a path. `app`, its desktop
    /// file id where the caller knows it, finds the apps whose icon name says
    /// nothing (a common one, or one several apps share).
    QString glyph(const QString &name, const QString &app = QString()) const;
    /// The icon an app came with, as a file, where the plain name would give
    /// the theme's: the icon theme is also Plasma's. Else empty.
    QString ownIcon(const QString &name) const;
    /// Whether a file is drawn in the color around it (it says so with KDE's
    /// stylesheet class, or currentColor), and not in colors of its own.
    static bool followsColor(const QString &file);

Q_SIGNALS:
    void changed();

private:
    QString drawing(const QString &name) const;
    QString nameForPath(const QString &path) const;
    void forget();

    QString m_theme;
    QStringList m_folders;
    mutable DefaultApps *m_defaults = nullptr;
    mutable QHash<QString, QString> m_found; ///< name, line feed, app -> file
    /// Icon files to the apps that name them (Icon= with a path).
    mutable QHash<QString, QString> m_paths;
    mutable QDeadlineTimer m_pathsStale;
};
