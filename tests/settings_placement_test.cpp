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
#include <QJsonObject>
#include <QTest>

class SettingsPlacementTest : public QObject
{
    Q_OBJECT

    static QStringList plugins()
    {
        return QStringLiteral(TICKTOCK_KCMS).split(QLatin1Char('|'), Qt::SkipEmptyParts);
    }

    static bool relevant(const KPluginMetaData &data)
    {
        auto result = KPluginFactory::instantiatePlugin<KCModuleData>(data, nullptr);
        if (!result.plugin) {
            qWarning("%s", qPrintable(result.errorString));
            return false;
        }
        const bool r = result.plugin->isRelevant();
        delete result.plugin;
        return r;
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
        QVERIFY(!raw.value(QLatin1String("X-KDE-System-Settings-Parent-Category")).toString().isEmpty());
    }

    void relevance_data()
    {
        metadata_data();
    }
    void relevance()
    {
        QFETCH(QString, plugin);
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
