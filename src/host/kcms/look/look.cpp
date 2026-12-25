// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Look and Sound (docs/settings-map.md, "Looks"):
// the theme source, the sound levels and the animation speeds. The theme
// itself is KDE's Global Theme module (Ember is a global theme, decision 14),
// and the sound theme is KDE's System Sounds; this page links to both.

#include "appappearance.h"
#include "settingsmodule.h"

#include <KConfig>
#include <KConfigGroup>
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
    /// The color scheme the Tick-Tock theme on the page asks apps to use (its
    /// theme format `appearance`), set by the page from the theme it loads;
    /// empty when it asks for none.
    Q_PROPERTY(QString appColorScheme MEMBER m_appColorScheme NOTIFY appColorSchemeChanged)
public:
    LookModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent,
                                 data,
                                 QStringList{QStringLiteral("ticktock-themes.kcfg")} + otherSpeeds(),
                                 otherSpeeds())
    {
    }

    /// Saves, then applies or restores the theme's app colors when the
    /// person changed the theme or the box: on a pick in settings, never at
    /// login (appappearance.h).
    void save() override
    {
        const Choice before = choice();
        TickTockSettingsModule::save();
        const Choice after = choice();
        if (before != after)
            ticktock::themes::updateAppAppearance(after.ticktock ? m_appColorScheme : QString(), after.appColors);
    }

Q_SIGNALS:
    void appColorSchemeChanged();

private:
    struct Choice {
        bool ticktock = true;
        QString name;
        bool appColors = true;
        bool operator==(const Choice &) const = default;
    };
    static Choice choice()
    {
        const KConfig rc(QStringLiteral("ticktockrc"));
        const KConfigGroup theme = rc.group(QStringLiteral("Theme"));
        return {theme.readEntry("Source", QString()) != QLatin1String("plasma"), theme.readEntry("Name", QString()), theme.readEntry("AppColors", true)};
    }

    QString m_appColorScheme;
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(LookModuleFactory, "kcm_ticktock_look.json", registerPlugin<LookModule>(); registerPlugin<TickTockModuleData>();)

#include "look.moc"
