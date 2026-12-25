// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Appearance & Style → Pie Animations (docs/settings-map.md,
// "Animation speed"; plan of 2026-12-23, answered 2026-12-25): each effect's
// own speed, in its owner's group. The global speed is Plasma's Animations
// page (kdeglobals AnimationDurationFactor); this page links to it. The plugin
// id stays kcm_ticktock_look, so links to the old Look and Sound page land
// here. Sounds moved to Tick-Tock Sounds; the theme to Plasma's Global Theme,
// Colors and Icons.

#include "settingsmodule.h"

#include <KPluginFactory>

namespace
{
/// The components whose own effect speeds this page sets, and nothing else.
QStringList otherSpeeds()
{
    return {QStringLiteral("ticktock-pie.kcfg"),
            QStringLiteral("controlssettings.kcfg"),
            QStringLiteral("timepiecesettings.kcfg"),
            QStringLiteral("windowssettings.kcfg"),
            QStringLiteral("notificationssettings.kcfg"),
            QStringLiteral("table.kcfg")};
}
} // namespace

class LookModule : public TickTockSettingsModule
{
    Q_OBJECT
public:
    LookModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent, data, otherSpeeds(), otherSpeeds())
    {
    }
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(LookModuleFactory, "kcm_ticktock_look.json", registerPlugin<LookModule>(); registerPlugin<TickTockModuleData>();)

#include "look.moc"
