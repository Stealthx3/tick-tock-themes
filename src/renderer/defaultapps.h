// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The person's default apps, by kind (the browser, the mail app, ...), as
// Plasma keeps them: the handlers in mimeapps.list (freedesktop's MIME
// applications specification) and the terminal in kdeglobals. Follows a change
// of either. For Ember's app icons: a kind's drawing is the default app's.

#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QStringList>

class DefaultApps : public QObject
{
    Q_OBJECT

public:
    struct Kind {
        QString key; ///< "browser"; its drawing is kinds/<key>.svg in the icon theme.
        QStringList handles; ///< The first of these with a handler decides. Empty: the terminal.
    };
    struct App {
        QString id; ///< Its desktop file's id, without ".desktop"; empty when there is none.
        QString icon; ///< The desktop file's Icon=, a name or a path.
        bool operator==(const App &) const = default;
    };
    static const QList<Kind> &kinds();

    explicit DefaultApps(QObject *parent = nullptr);
    App of(const QString &kind) const;

    /// The desktop file of an id (".desktop" optional), and its Icon=.
    static QString desktopFile(const QString &id);
    static QString iconOf(const QString &desktopFile);

Q_SIGNALS:
    void changed();

private:
    void read();
    QHash<QString, App> m_apps;
};
