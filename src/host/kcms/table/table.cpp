// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → The Table (docs/settings-map.md): the
// wallpaper scope, through tick-tock-table's schema. The wallpaper itself,
// widgets, desktops and screens are set from the Table pie and KDE's own
// modules.

#include "settingsmodule.h"

#include <KPluginFactory>

class TableModule : public TickTockSettingsModule
{
    Q_OBJECT
public:
    TableModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent, data, {QStringLiteral("table.kcfg")})
    {
    }
};

K_PLUGIN_CLASS_WITH_JSON(TableModule, "kcm_ticktock_table.json")

#include "table.moc"
