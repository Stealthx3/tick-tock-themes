// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Workspace → Timepiece → Tray Apps (maintainer, 2026-12-25,
// answer 8: the Tray settings window of plate p. 98 becomes a sub-page). Per
// tray app, staged and written on Apply into ticktockrc
// [Timepiece][TrayApps][<key>] (tick-tock-timepiece docs/dbus.md):
//   Visibility  always | attention | never (absent: the app's default)
//   FullScreen  true (absent: false)
//   Screens     a string list (absent: every screen)
//   Schedule    "<days> HH:MM-HH:MM; ..." (absent: no schedule)
// The apps come from the running Timepiece (org.ticktock.Timepiece
// TrayApps() and Screens()); without it, from the settings kept in the file.
// "When" is one choice, as in the window: Always, Per screen or On a schedule.

#pragma once

#include <QMap>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class TrayAppsSettings : public QObject
{
    Q_OBJECT
    /// {key, label, icon, running, status, defaultVisibility, defaultSource}
    /// per app, in the Timepiece's order, then apps known only from settings.
    Q_PROPERTY(QVariantList apps READ apps NOTIFY appsChanged)
    /// The screens the Per screen choice offers: the connected ones.
    Q_PROPERTY(QStringList screens READ screens NOTIFY appsChanged)
    /// Whether the list came from a running Timepiece.
    Q_PROPERTY(bool timepieceRunning READ timepieceRunning NOTIFY appsChanged)
    /// Bumped on every staged change, for QML bindings to re-read.
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit TrayAppsSettings(QObject *parent = nullptr);

    QVariantList apps() const;
    QStringList screens() const;
    bool timepieceRunning() const;
    int revision() const;

    /// Asks the running Timepiece again (also done by load()).
    Q_INVOKABLE void refresh();
    /// For tests: the apps and screens as TrayApps() and Screens() would give them.
    Q_INVOKABLE void useTimepieceAnswer(const QString &trayAppsJson, const QStringList &screens);

    Q_INVOKABLE QString visibility(const QString &key) const; ///< own choice, or ""
    Q_INVOKABLE void setVisibility(const QString &key, const QString &value);
    Q_INVOKABLE bool fullScreen(const QString &key) const;
    Q_INVOKABLE void setFullScreen(const QString &key, bool on);
    Q_INVOKABLE QString when(const QString &key) const; ///< always, screens or schedule
    Q_INVOKABLE void setWhen(const QString &key, const QString &value);
    /// The connected screens, then those kept in this app's setting.
    Q_INVOKABLE QStringList screensFor(const QString &key) const;
    Q_INVOKABLE bool screenChosen(const QString &key, const QString &screen) const;
    Q_INVOKABLE void setScreenChosen(const QString &key, const QString &screen, bool on);
    /// The schedule as {days: [1..7, Monday first], from, to} ranges.
    Q_INVOKABLE QVariantList ranges(const QString &key) const;
    /// Changes range `index` (a new one past the end) by `change`; a range
    /// left with no weekday goes, and with none left the schedule goes.
    Q_INVOKABLE void editRange(const QString &key, int index, const QVariantMap &change);

    /// "Mon,Tue 09:00-17:00; Sat 10:00-12:00" and back (spans such as
    /// Mon-Fri are read too). Public for tests.
    static QVariantList parseSchedule(const QString &text);
    static QString formatSchedule(const QVariantList &ranges);

    void load();
    void save();
    void defaults();
    bool isSaveNeeded() const;
    bool isDefaults() const;

Q_SIGNALS:
    void appsChanged();
    void changed();

private:
    using Settings = QMap<QString, QVariantMap>; // key → {Visibility, FullScreen, Screens, Schedule}
    static Settings read();
    void stage(const QString &key, const QVariantMap &values);
    void rebuildApps();

    Settings m_saved, m_staged;
    QVariantList m_fromTimepiece, m_apps;
    QStringList m_screens;
    bool m_running = false;
    int m_revision = 0;
};
