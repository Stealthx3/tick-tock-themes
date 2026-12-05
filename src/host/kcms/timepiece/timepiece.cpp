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

K_PLUGIN_CLASS_WITH_JSON(TimepieceModule, "kcm_ticktock_timepiece.json")

#include "timepiece.moc"
