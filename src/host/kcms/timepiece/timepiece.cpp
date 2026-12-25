// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → The Timepiece (docs/settings-map.md): the
// same settings as the Timepiece pie's slices, which stay as quick controls
// (maintainer, 2026-12-02): placement, clock face, always-shown status
// glyphs and the move modifier, through tick-tock-timepiece's schema.

#include "settingsmodule.h"

#include <KPluginFactory>

class TimepieceModule : public TickTockSettingsModule
{
    Q_OBJECT
public:
    TimepieceModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent, data, {QStringLiteral("timepiecesettings.kcfg")})
    {
    }
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(TimepieceModuleFactory, "kcm_ticktock_timepiece.json", registerPlugin<TimepieceModule>(); registerPlugin<TickTockModuleData>();)

#include "timepiece.moc"
