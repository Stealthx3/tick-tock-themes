// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Notifications (docs/settings-map.md): the
// hide delay and Do not disturb, through tick-tock-notifications' schema.

#include "settingsmodule.h"

#include <KPluginFactory>

class NotificationsModule : public TickTockSettingsModule
{
    Q_OBJECT
public:
    NotificationsModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent, data, {QStringLiteral("notificationssettings.kcfg")})
    {
    }
};

K_PLUGIN_CLASS_WITH_JSON(NotificationsModule, "kcm_ticktock_notifications.json")

#include "notifications.moc"
