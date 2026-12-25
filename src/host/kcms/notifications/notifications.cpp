// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Notifications (docs/settings-map.md): the
// hide delay and Do not disturb, through tick-tock-notifications' schema.

#include "settingsmodule.h"

#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>
#include <QMap>
#include <QSet>

class NotificationsModule : public TickTockSettingsModule
{
    Q_OBJECT
    /// The apps with their own hide delay, as staged: {id, delay}.
    Q_PROPERTY(QVariantList appDelays READ appDelays NOTIFY appDelaysChanged)
    /// The apps muted from the notification pie (Mute app), saved or staged:
    /// {id, muted}. Listed so they can be unmuted here (live walk LW-17).
    Q_PROPERTY(QVariantList appMutes READ appMutes NOTIFY appDelaysChanged)

public:
    NotificationsModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent, data, {QStringLiteral("notificationssettings.kcfg")})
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

    QVariantList appMutes() const
    {
        QVariantList out;
        QStringList ids = (m_mutedSaved | m_muted).values();
        ids.sort();
        for (const QString &id : std::as_const(ids))
            out << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("muted"), m_muted.contains(id)}};
        return out;
    }
    /// Stages muting or unmuting an app.
    Q_INVOKABLE void setAppMuted(const QString &app, bool muted)
    {
        if (app.isEmpty())
            return;
        if (muted)
            m_muted.insert(app);
        else
            m_muted.remove(app);
        Q_EMIT appDelaysChanged();
        settingsChanged();
    }

    void load() override
    {
        TickTockSettingsModule::load();
        m_saved = read();
        m_delays = m_saved;
        m_mutedSaved = readMuted();
        m_muted = m_mutedSaved;
        Q_EMIT appDelaysChanged();
        settingsChanged();
    }
    void save() override
    {
        TickTockSettingsModule::save();
        // [Notifications][Applications][<app>] HideDelay, written with
        // KConfigGroup; the app's other keys (Mute) stay.
        KConfigGroup apps = group();
        for (auto it = m_saved.cbegin(); it != m_saved.cend(); ++it) {
            if (!m_delays.contains(it.key()))
                apps.group(it.key()).deleteEntry("HideDelay", KConfig::Notify);
        }
        for (auto it = m_delays.cbegin(); it != m_delays.cend(); ++it) {
            if (m_saved.value(it.key()) != it.value())
                apps.group(it.key()).writeEntry("HideDelay", it.value(), KConfig::Notify);
        }
        // Mute is tick-tock-notifications' key (Mute app): unmuting deletes it.
        for (const QString &app : std::as_const(m_mutedSaved)) {
            if (!m_muted.contains(app))
                apps.group(app).deleteEntry("Mute", KConfig::Notify);
        }
        for (const QString &app : std::as_const(m_muted)) {
            if (!m_mutedSaved.contains(app))
                apps.group(app).writeEntry("Mute", true, KConfig::Notify);
        }
        apps.sync();
        m_saved = m_delays;
        m_mutedSaved = m_muted;
        settingsChanged();
    }
    void defaults() override
    {
        TickTockSettingsModule::defaults();
        m_delays.clear();
        m_muted.clear();
        Q_EMIT appDelaysChanged();
        settingsChanged();
    }

Q_SIGNALS:
    void appDelaysChanged();

protected:
    bool isSaveNeeded() const override
    {
        return m_delays != m_saved || m_muted != m_mutedSaved;
    }
    bool isDefaults() const override
    {
        return m_delays.isEmpty() && m_muted.isEmpty();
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
    static QSet<QString> readMuted()
    {
        QSet<QString> out;
        const KConfigGroup apps = group();
        const QStringList names = apps.groupList();
        for (const QString &app : names) {
            if (apps.group(app).readEntry("Mute", false))
                out.insert(app);
        }
        return out;
    }

    QMap<QString, QString> m_saved, m_delays;
    QSet<QString> m_mutedSaved, m_muted;
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(NotificationsModuleFactory, "kcm_ticktock_notifications.json", registerPlugin<NotificationsModule>(); registerPlugin<TickTockModuleData>();)

#include "notifications.moc"
