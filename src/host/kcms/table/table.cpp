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

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(TableModuleFactory, "kcm_ticktock_table.json", registerPlugin<TableModule>(); registerPlugin<TickTockModuleData>();)

#include "table.moc"
