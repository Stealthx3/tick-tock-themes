// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Input & Output → Pie input (docs/settings-map.md; plan of
// 2026-12-23, answered 2026-12-25): which inputs zoom a pie (tick-tock-input's
// [Input]) and which summons open the Table's widget overlay besides Plasma's
// keyboard shortcut (tick-tock-table's [Table]). Each through its owner's
// installed schema.

#include "settingsmodule.h"

#include <KPluginFactory>

class InputModule : public TickTockSettingsModule
{
    Q_OBJECT
public:
    InputModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent, data, {QStringLiteral("ticktock-input.kcfg"), QStringLiteral("table.kcfg")})
    {
    }
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(InputModuleFactory, "kcm_ticktock_input.json", registerPlugin<InputModule>(); registerPlugin<TickTockModuleData>();)

#include "input.moc"
