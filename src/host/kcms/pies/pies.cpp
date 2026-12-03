// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Pies (docs/settings-map.md, "Pies and
// navigation"): the context menu style and the apps that keep the classic
// list (tick-tock-context-pies' [ContextMenus]), the remembered pie sizes
// (tick-tock-pie-engine's [Pie][Zoom], a subgroup, edited with KConfigGroup)
// and the home pie's layout (tick-tock-home-search's [Home] Slices).

#include "settingsmodule.h"

#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>

class PiesModule : public TickTockSettingsModule
{
    Q_OBJECT
    /// How many pies have a remembered size ([Pie][Zoom]).
    Q_PROPERTY(int rememberedZooms READ rememberedZooms NOTIFY zoomsChanged)
    /// Whether Apply will forget every remembered pie size.
    Q_PROPERTY(bool forgetZooms READ forgetZooms WRITE setForgetZooms NOTIFY zoomsChanged)

public:
    PiesModule(QObject *parent, const KPluginMetaData &data)
        : TickTockSettingsModule(parent,
                                 data,
                                 {QStringLiteral("contextmenusettings.kcfg"), QStringLiteral("homesettings.kcfg"), QStringLiteral("ticktock-pie.kcfg")})
    {
    }

    int rememberedZooms() const
    {
        const KConfigGroup zooms = zoomGroup();
        return int(zooms.keyList().size() + zooms.groupList().size()); // per pie, and per device
    }
    bool forgetZooms() const
    {
        return m_forgetZooms;
    }
    void setForgetZooms(bool forget)
    {
        if (forget == m_forgetZooms)
            return;
        m_forgetZooms = forget;
        Q_EMIT zoomsChanged();
        settingsChanged();
    }

    void load() override
    {
        TickTockSettingsModule::load();
        m_forgetZooms = false;
        Q_EMIT zoomsChanged();
        settingsChanged();
    }
    void save() override
    {
        TickTockSettingsModule::save();
        if (m_forgetZooms) {
            KConfigGroup zooms = zoomGroup();
            zooms.deleteGroup(KConfig::Notify);
            zooms.sync();
            m_forgetZooms = false;
            Q_EMIT zoomsChanged();
            settingsChanged();
        }
    }
    void defaults() override
    {
        TickTockSettingsModule::defaults();
        setForgetZooms(rememberedZooms() > 0);
    }

Q_SIGNALS:
    void zoomsChanged();

protected:
    bool isSaveNeeded() const override
    {
        return m_forgetZooms;
    }
    bool isDefaults() const override
    {
        return rememberedZooms() == 0 || m_forgetZooms;
    }

private:
    KConfigGroup zoomGroup() const
    {
        KSharedConfigPtr rc = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
        rc->reparseConfiguration();
        return KConfigGroup(rc, QStringLiteral("Pie")).group(QStringLiteral("Zoom"));
    }

    bool m_forgetZooms = false;
};

K_PLUGIN_CLASS_WITH_JSON(PiesModule, "kcm_ticktock_pies.json")

#include "pies.moc"
