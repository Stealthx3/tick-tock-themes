// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Colors & Themes → Tick-Tock Sounds, beside System Sounds
// (docs/settings-map.md; plan of 2026-12-23, answered 2026-12-25): the theme's
// sound layer, All sounds, the category volumes and each sound's level. Only
// themes' [Sound] group is loaded, so Defaults and Apply leave [Theme] and
// [Animation] alone. The sound theme itself is Plasma's System Sounds.

#include "settingsmodule.h"

#include <KPluginFactory>

class SoundsModule : public TickTockSettingsModule
{
    Q_OBJECT
public:
    SoundsModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent,
                                 data,
                                 {QStringLiteral("ticktock-themes.kcfg")},
                                 {},
                                 {{QStringLiteral("ticktock-themes.kcfg"), {QStringLiteral("Sound")}}})
    {
    }
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(SoundsModuleFactory, "kcm_ticktock_sounds.json", registerPlugin<SoundsModule>(); registerPlugin<TickTockModuleData>();)

#include "sounds.moc"
