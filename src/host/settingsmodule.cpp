// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "settingsmodule.h"

#include <KConfigLoader>
#include <KConfigPropertyMap>
#include <KCoreConfigSkeleton>
#include <KSharedConfig>
#include <QFile>
#include <QStandardPaths>

namespace
{
const QLatin1String ThemesSchema("ticktock-themes.kcfg");
}

TickTockSettingsModule::TickTockSettingsModule(QObject *parent, const KPluginMetaData &data, const QStringList &schemas)
    : KQuickManagedConfigModule(parent, data)
{
    setButtons(Help | Apply | Default);
    KSharedConfigPtr rc = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
    for (const QString &schema : schemas) {
        const QString path = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QLatin1String("config.kcfg/") + schema);
        if (path.isEmpty()) {
            m_missing << schema;
            continue;
        }
        auto *file = new QFile(path, this); // KConfigLoader opens it
        Loaded l;
        l.loader = new KConfigLoader(rc, file, this);
        if (schema != ThemesSchema) {
            // The shared speed is written only through themes' schema.
            const auto items = l.loader->items();
            for (KConfigSkeletonItem *item : items) {
                if (item->group() == QLatin1String("Animation"))
                    l.loader->removeItem(item->name());
            }
        }
        registerSettings(l.loader);
        l.map = new KConfigPropertyMap(l.loader, this);
        l.map->setNotify(true); // components follow on Apply
        connect(l.map, &KConfigPropertyMap::valueChanged, this, [this] {
            settingsChanged();
        });
        m_loaded.insert(schema, l);
    }
}

QStringList TickTockSettingsModule::missingSchemas() const
{
    return m_missing;
}

QObject *TickTockSettingsModule::settings(const QString &schema) const
{
    return m_loaded.value(schema).map;
}

bool TickTockSettingsModule::has(const QString &schema, const QString &entry) const
{
    const Loaded l = m_loaded.value(schema);
    return l.loader && l.loader->findItemByName(entry);
}

QStringList TickTockSettingsModule::choices(const QString &schema, const QString &entry) const
{
    const Loaded l = m_loaded.value(schema);
    auto *item = l.loader ? dynamic_cast<KCoreConfigSkeleton::ItemEnum *>(l.loader->findItemByName(entry)) : nullptr;
    QStringList names;
    if (item) {
        for (const auto &c : item->choices())
            names << c.name;
    }
    return names;
}

void TickTockSettingsModule::refreshMaps()
{
    // The property maps follow their skeletons when these say they changed.
    for (const Loaded &l : std::as_const(m_loaded))
        Q_EMIT l.loader->configChanged();
}

void TickTockSettingsModule::load()
{
    KQuickManagedConfigModule::load();
    refreshMaps();
}

void TickTockSettingsModule::defaults()
{
    KQuickManagedConfigModule::defaults();
    refreshMaps();
}

#include "moc_settingsmodule.cpp"
