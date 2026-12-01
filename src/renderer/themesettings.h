// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The shell's Theme settings, read from ~/.config/ticktockrc [Theme]
// (docs/settings-conventions.md; maintainer decision 18, 2026-12-01):
// `Source` ("ticktock" or "plasma") and `Name` (the Tick-Tock theme: a shipped
// name, an installed id or a folder; empty is Ember). ActiveTheme starts from
// them. Read only: the shell's settings page writes the group.
//
// TICKTOCK_THEME_SOURCE, when it names a source, wins over the file (for
// development and tests). Changes are followed live through KConfigWatcher.
// Without KDE Frameworks' KConfig it reads nothing: the defaults.

#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

#include <memory>

class ThemeSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    /// "ticktock" (the default) or "plasma".
    Q_PROPERTY(QString source READ source NOTIFY changed)
    /// The Tick-Tock theme to load; empty is Ember.
    Q_PROPERTY(QString name READ name NOTIFY changed)

public:
    explicit ThemeSettings(QObject *parent = nullptr);
    ~ThemeSettings() override;

    QString source() const;
    QString name() const;

    /// Reads the settings again (also done on every change it watches).
    Q_INVOKABLE void reload();

Q_SIGNALS:
    void changed();

private:
    struct Private;
    std::unique_ptr<Private> d;
};
