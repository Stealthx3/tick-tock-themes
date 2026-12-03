// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Pies (docs/settings-map.md, "Pies and
// navigation"): the context menu style and the apps that keep the classic
// list (tick-tock-context-pies' [ContextMenus]), the remembered pie sizes
// (tick-tock-pie-engine's [Pie][Zoom], a subgroup, edited with KConfigGroup)
// and the home pie's layout (tick-tock-home-search's [Home] Slices).

#include "settingsmodule.h"

#include <KApplicationTrader>
#include <KConfigGroup>
#include <KPluginFactory>
#include <KService>
#include <KSharedConfig>
#include <QVariantMap>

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

    /// The installed applications, for the classic-list picker: id (the
    /// desktop id without ".desktop"), name and icon, by name.
    Q_INVOKABLE QVariantList applications() const
    {
        QVariantList apps;
        const KService::List services = KApplicationTrader::query([](const KService::Ptr &s) {
            return !s->noDisplay();
        });
        for (const KService::Ptr &s : services) {
            QString id = s->desktopEntryName();
            apps << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("name"), s->name()}, {QStringLiteral("icon"), s->icon()}};
        }
        std::sort(apps.begin(), apps.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap().value(QStringLiteral("name")).toString().localeAwareCompare(b.toMap().value(QStringLiteral("name")).toString()) < 0;
        });
        return apps;
    }
    /// An application's name and icon by id, for the list ({} when unknown).
    Q_INVOKABLE QVariantMap application(const QString &id) const
    {
        const KService::Ptr s = KService::serviceByDesktopName(id);
        if (!s)
            return {};
        return {{QStringLiteral("id"), id}, {QStringLiteral("name"), s->name()}, {QStringLiteral("icon"), s->icon()}};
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
