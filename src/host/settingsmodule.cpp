// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "settingsmodule.h"

#include <KConfigLoader>
#include <KApplicationTrader>
#include <KConfigPropertyMap>
#include <KService>
#include <KCoreConfigSkeleton>
#include <KSharedConfig>
#include <kcmutils_version.h>
#include <QFile>
#include <QSet>
#include <QStandardPaths>
#include <QXmlStreamReader>

namespace
{
const QLatin1String ThemesSchema("ticktock-themes.kcfg");

/// The groups a schema declares as subgroups (parentGroupName). KConfigLoader
/// ignores the parent and would read and write them as top-level groups, so
/// modules edit these with KConfigGroup instead (integration session,
/// 2026-12-02).
QSet<QString> subgroupsOf(const QString &path)
{
    QSet<QString> names;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return names;
    QXmlStreamReader xml(&f);
    while (!xml.atEnd()) {
        if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == QLatin1String("group")
            && !xml.attributes().value(QLatin1String("parentGroupName")).isEmpty())
            names.insert(xml.attributes().value(QLatin1String("name")).toString());
    }
    return names;
}
} // namespace

TickTockSettingsModule::TickTockSettingsModule(QObject *parent,
                                               const KPluginMetaData &data,
                                               const QStringList &schemas,
                                               const QStringList &speedsOnly,
                                               const QHash<QString, QStringList> &keepOnly)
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
        // Not written from here: the shared speed outside themes' schema, and
        // a schema's subgroups, which KConfigLoader cannot place.
        const QSet<QString> subgroups = subgroupsOf(path);
        const auto items = l.loader->items();
        const QStringList keep = keepOnly.value(schema);
        for (KConfigSkeletonItem *item : items) {
            if ((!keep.isEmpty() && !keep.contains(item->group()) && !keep.contains(item->group() + QLatin1Char('/') + item->name())) || (schema != ThemesSchema && item->group() == QLatin1String("Animation")) || subgroups.contains(item->group())
                // Speeds belong to the one page that shows them (Look and Sound,
                // which names its schemas in speedsOnly); elsewhere they are
                // left alone.
                || (schema != ThemesSchema && speedsOnly.contains(schema) != item->name().endsWith(QLatin1String("Speed"))))
                l.loader->removeItem(item->name());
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

void TickTockSettingsModule::resetToDefault(const QString &schema, const QString &entry)
{
    const Loaded l = m_loaded.value(schema);
    KConfigSkeletonItem *item = l.loader ? l.loader->findItemByName(entry) : nullptr;
    if (!item)
        return;
    item->setDefault();
    refreshMaps();
    settingsChanged();
}

QVariantList TickTockSettingsModule::applications() const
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
QVariantMap TickTockSettingsModule::application(const QString &id) const
{
    const KService::Ptr s = KService::serviceByDesktopName(id);
    if (!s)
        return {};
    return {{QStringLiteral("id"), id}, {QStringLiteral("name"), s->name()}, {QStringLiteral("icon"), s->icon()}};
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

TickTockModuleData::TickTockModuleData(QObject *parent)
    : KCModuleData(parent)
{
    // KCMUtils 6.18 added relevance. Older Frameworks (Debian 13, outside
    // the supported range) show the pages in every session.
#if KCMUTILS_VERSION >= QT_VERSION_CHECK(6, 18, 0)
    setRelevant(inTickTockSession());
#endif
}

bool TickTockModuleData::inTickTockSession()
{
    return qgetenv("TICKTOCK_SESSION") == "1";
}
