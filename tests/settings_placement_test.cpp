// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Where System Settings shows Tick-Tock's modules (docs/settings-conventions.md;
// maintainer, 2026-12-25): every module lists the four form factors, asks
// System Settings to consult its data, and that data makes the page relevant
// only in the Tick-Tock session (TICKTOCK_SESSION=1).

#include <KCModuleData>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <QFileInfo>
#include <QJsonArray>
#include <QHash>
#include <QJsonObject>
#include <QTest>
#include <kcmutils_version.h>

class SettingsPlacementTest : public QObject
{
    Q_OBJECT

    static QStringList plugins()
    {
        return QStringLiteral(TICKTOCK_KCMS).split(QLatin1Char('|'), Qt::SkipEmptyParts);
    }

    static bool relevant(const KPluginMetaData &data)
    {
#if KCMUTILS_VERSION < QT_VERSION_CHECK(6, 18, 0)
        Q_UNUSED(data);
        return true;
#else
        auto result = KPluginFactory::instantiatePlugin<KCModuleData>(data, nullptr);
        if (!result.plugin) {
            qWarning("%s", qPrintable(result.errorString));
            return false;
        }
        const bool r = result.plugin->isRelevant();
        delete result.plugin;
        return r;
#endif
    }

private Q_SLOTS:
    void metadata_data()
    {
        QTest::addColumn<QString>("plugin");
        for (const QString &p : plugins())
            QTest::newRow(qPrintable(QFileInfo(p).baseName())) << p;
    }
    void metadata()
    {
        QFETCH(QString, plugin);
        const KPluginMetaData data(plugin);
        QVERIFY2(data.isValid(), qPrintable(plugin));
        const QJsonObject raw = data.rawData();
        QVERIFY(raw.value(QLatin1String("X-KDE-System-Settings-Uses-ModuleData")).toBool());
        QStringList factors;
        for (const QJsonValue &v : raw.value(QLatin1String("X-KDE-FormFactors")).toArray())
            factors << v.toString();
        factors.sort();
        QCOMPARE(factors, (QStringList{QStringLiteral("desktop"), QStringLiteral("handset"), QStringLiteral("mediacenter"), QStringLiteral("tablet")}));
        // Each page's place in Plasma's categories (docs/settings-map.md).
        static const QHash<QString, QString> category{
            {QStringLiteral("kcm_ticktock_look"), QStringLiteral("appearance")},
            {QStringLiteral("kcm_ticktock_notifications"), QStringLiteral("applications")},
            {QStringLiteral("kcm_ticktock_sounds"), QStringLiteral("themes")},
            {QStringLiteral("kcm_ticktock_pies"), QStringLiteral("workspace")},
            {QStringLiteral("kcm_ticktock_timepiece"), QStringLiteral("workspace")},
            {QStringLiteral("kcm_ticktock_table"), QStringLiteral("workspace")},
            {QStringLiteral("kcm_ticktock_input"), QStringLiteral("input-devices")},
        };
        QVERIFY2(category.contains(data.pluginId()), qPrintable(data.pluginId()));
        QCOMPARE(raw.value(QLatin1String("X-KDE-System-Settings-Parent-Category")).toString(), category.value(data.pluginId()));
    }

    void relevance_data()
    {
        metadata_data();
    }
    void relevance()
    {
        QFETCH(QString, plugin);
#if KCMUTILS_VERSION < QT_VERSION_CHECK(6, 18, 0)
        QSKIP("KCMUtils before 6.18 has no relevance; pages show in every session");
#endif
        const KPluginMetaData data(plugin);
        qputenv("TICKTOCK_SESSION", "1");
        QVERIFY2(relevant(data), "hidden in the Tick-Tock session");
        qunsetenv("TICKTOCK_SESSION");
        QVERIFY2(!relevant(data), "shown in a plain Plasma session");
        // tick-tock-session's end leaves an empty one in D-Bus's environment.
        qputenv("TICKTOCK_SESSION", "");
        QVERIFY2(!relevant(data), "shown with an emptied marker");
    }
};

QTEST_GUILESS_MAIN(SettingsPlacementTest)
#include "settings_placement_test.moc"
