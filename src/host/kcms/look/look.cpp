// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Look and Sound (docs/settings-map.md, "Looks"):
// the theme source, the sound levels and the animation speeds. The theme
// itself is KDE's Global Theme module (Ember is a global theme, decision 14),
// and the sound theme is KDE's System Sounds; this page links to both.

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
        : TickTockSettingsModule(parent,
                                 data,
                                 QStringList{QStringLiteral("ticktock-themes.kcfg")} + otherSpeeds(),
                                 otherSpeeds())
    {
    }
};

K_PLUGIN_CLASS_WITH_JSON(LookModule, "kcm_ticktock_look.json")

#include "look.moc"
