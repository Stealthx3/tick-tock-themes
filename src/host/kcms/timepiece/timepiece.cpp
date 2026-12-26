// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Workspace → Timepiece (docs/settings-map.md): the
// same settings as the Timepiece pie's slices, which stay as quick controls
// (maintainer, 2026-12-02): placement, clock face, always-shown status
// glyphs and the move modifier, through tick-tock-timepiece's schema; and,
// on its Tray Apps sub-page, each tray app's settings (trayapps.h), which the
// Tray settings window held until 2026-12-25.

#include "settingsmodule.h"
#include "trayapps.h"

#include <KPluginFactory>

class TimepieceModule : public TickTockSettingsModule
{
    Q_OBJECT
    /// The Tray Apps sub-page's settings (trayapps.h).
    Q_PROPERTY(QObject *trayApps READ trayApps CONSTANT)
    /// Opened with the argument "tray-apps" (Configure… in the Timepiece
    /// pie: systemsettings --args tray-apps kcm_ticktock_timepiece): the page
    /// opens at its Tray Apps sub-page.
    Q_PROPERTY(bool openTrayApps READ openTrayApps CONSTANT)
public:
    TimepieceModule(QObject *parent, const KPluginMetaData &data, const QVariantList &args)
        : TickTockSettingsModule(parent, data, {QStringLiteral("timepiecesettings.kcfg")})
        , m_tray(new TrayAppsSettings(this))
    {
        for (const QVariant &a : args)
            m_openTrayApps = m_openTrayApps || a.toString().split(QLatin1Char(' ')).contains(QStringLiteral("tray-apps"));
        connect(m_tray, &TrayAppsSettings::changed, this, [this] {
            settingsChanged();
        });
    }

    QObject *trayApps() const
    {
        return m_tray;
    }
    bool openTrayApps() const
    {
        return m_openTrayApps;
    }

    void load() override
    {
        TickTockSettingsModule::load();
        m_tray->load();
    }
    void save() override
    {
        TickTockSettingsModule::save();
        m_tray->save();
    }
    void defaults() override
    {
        TickTockSettingsModule::defaults();
        m_tray->defaults();
    }

protected:
    bool isSaveNeeded() const override
    {
        return m_tray->isSaveNeeded();
    }
    bool isDefaults() const override
    {
        return m_tray->isDefaults();
    }

private:
    TrayAppsSettings *m_tray;
    bool m_openTrayApps = false;
};

// The module, and its data: System Settings hides the page outside the
// Tick-Tock session (TickTockModuleData, docs/settings-conventions.md).
K_PLUGIN_FACTORY_WITH_JSON(TimepieceModuleFactory, "kcm_ticktock_timepiece.json", registerPlugin<TimepieceModule>(); registerPlugin<TickTockModuleData>();)

#include "timepiece.moc"
