// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Apps & Windows → Tick-Tock Notifications
// (docs/settings-map.md; plan of 2026-12-23, answered 2026-12-25): the daily
// Do not disturb hours, through tick-tock-notifications' schema (that entry
// only, so Defaults leaves the moved keys alone), and each app's own hide
// delay. The hide delay for every app, Do not disturb and muting an app's
// popups are Plasma's Notifications page. The plugin id is kept, so links to
// the old Notifications page land here.

#include "settingsmodule.h"

#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>
#include <QMap>

class NotificationsModule : public TickTockSettingsModule
{
    Q_OBJECT
    /// The apps with their own hide delay, as staged: {id, delay}.
    Q_PROPERTY(QVariantList appDelays READ appDelays NOTIFY appDelaysChanged)

public:
    NotificationsModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent,
                                 data,
                                 {QStringLiteral("notificationssettings.kcfg")},
                                 {},
                                 {{QStringLiteral("notificationssettings.kcfg"), {QStringLiteral("Notifications/DoNotDisturbHours")}}})
    {
    }

    QVariantList appDelays() const
    {
        QVariantList out;
        for (auto it = m_delays.cbegin(); it != m_delays.cend(); ++it)
            out << QVariantMap{{QStringLiteral("id"), it.key()}, {QStringLiteral("delay"), it.value()}};
        return out;
    }
    /// Stages an app's own hide delay; an empty delay removes it.
    Q_INVOKABLE void setAppDelay(const QString &app, const QString &delay)
    {
        if (app.isEmpty())
            return;
        if (delay.isEmpty())
            m_delays.remove(app);
        else
            m_delays.insert(app, delay);
        Q_EMIT appDelaysChanged();
        settingsChanged();
    }

    void load() override
    {
        TickTockSettingsModule::load();
        m_saved = read();
        m_delays = m_saved;
        Q_EMIT appDelaysChanged();
        settingsChanged();
    }
    void save() override
    {
        TickTockSettingsModule::save();
        // [Notifications][Applications][<app>] HideDelay, written with
        // KConfigGroup; the app's other keys stay.
        KConfigGroup apps = group();
        for (auto it = m_saved.cbegin(); it != m_saved.cend(); ++it) {
            if (!m_delays.contains(it.key()))
                apps.group(it.key()).deleteEntry("HideDelay", KConfig::Notify);
        }
        for (auto it = m_delays.cbegin(); it != m_delays.cend(); ++it) {
            if (m_saved.value(it.key()) != it.value())
                apps.group(it.key()).writeEntry("HideDelay", it.value(), KConfig::Notify);
        }
        apps.sync();
        m_saved = m_delays;
        settingsChanged();
    }
    void defaults() override
    {
        TickTockSettingsModule::defaults();
        m_delays.clear();
        Q_EMIT appDelaysChanged();
        settingsChanged();
    }

Q_SIGNALS:
    void appDelaysChanged();

protected:
    bool isSaveNeeded() const override
    {
        return m_delays != m_saved;
    }
    bool isDefaults() const override
    {
        return m_delays.isEmpty();
    }

private:
    static KConfigGroup group()
    {
        KSharedConfigPtr rc = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
        rc->reparseConfiguration();
        return KConfigGroup(rc, QStringLiteral("Notifications")).group(QStringLiteral("Applications"));
    }
    static QMap<QString, QString> read()
    {
        QMap<QString, QString> out;
        const KConfigGroup apps = group();
        const QStringList names = apps.groupList();
        for (const QString &app : names) {
            const QString delay = apps.group(app).readEntry("HideDelay", QString());
            if (!delay.isEmpty())
                out.insert(app, delay);
        }
        return out;
    }
    QMap<QString, QString> m_saved, m_delays;
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(NotificationsModuleFactory, "kcm_ticktock_notifications.json", registerPlugin<NotificationsModule>(); registerPlugin<TickTockModuleData>();)

#include "notifications.moc"
