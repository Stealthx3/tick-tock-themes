// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Where System Settings shows Tick-Tock's modules (docs/settings-conventions.md;
// maintainer, 2026-12-25): every module lists the four form factors, asks
// System Settings to consult its data, and that data makes the page relevant
// only in the Tick-Tock session (TICKTOCK_SESSION=1).

#include <KCModuleData>
#include <KConfigGroup>
#include <KDesktopFile>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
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
        // Every page is in Tick-Tock's own section (maintainer, 2026-12-31).
        QCOMPARE(raw.value(QLatin1String("X-KDE-System-Settings-Parent-Category")).toString(), QStringLiteral("ticktock"));
    }

    // Every page in the sources, also one left out of the build's list above:
    // in Tick-Tock's section, in the maintainer's order, each at its own weight.
    void everyPageIsInTheSection()
    {
        QStringList built;
        for (const QString &p : plugins())
            built << QFileInfo(p).baseName();
        QMap<int, QString> order;
        QDirIterator it(QStringLiteral(KCMS_SOURCE_DIR), {QStringLiteral("kcm_*.json")}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QFile file(it.next());
            const QString id = it.fileInfo().baseName();
            QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(id));
            const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
            QVERIFY2(json.value(QLatin1String("X-KDE-System-Settings-Parent-Category")).toString() == QLatin1String("ticktock"), qPrintable(id));
            QVERIFY2(built.contains(id), qPrintable(id + QStringLiteral(" is not in this test's list (tests/CMakeLists.txt)")));
            const int weight = json.value(QLatin1String("X-KDE-Weight")).toInt();
            QVERIFY2(weight > 0 && !order.contains(weight), qPrintable(id));
            order.insert(weight, id);
        }
        QCOMPARE(order.values(),
                 (QStringList{QStringLiteral("kcm_ticktock_pies"),
                              QStringLiteral("kcm_ticktock_timepiece"),
                              QStringLiteral("kcm_ticktock_table"),
                              QStringLiteral("kcm_ticktock_notifications"),
                              QStringLiteral("kcm_ticktock_input"),
                              QStringLiteral("kcm_ticktock_look"),
                              QStringLiteral("kcm_ticktock_sounds")}));
    }

    // The section itself: top level, and last. Plasma's own top-level
    // categories weigh at most 100 (6.6 to 6.8), as does one without a weight.
    void theSectionIsLast()
    {
        const KDesktopFile file(QStringLiteral(CATEGORY_FILE));
        const KConfigGroup group = file.desktopGroup();
        QCOMPARE(group.readEntry("X-KDE-System-Settings-Category"), QStringLiteral("ticktock"));
        QCOMPARE(group.readEntry("X-KDE-System-Settings-Parent-Category"), QString());
        QCOMPARE(file.readName(), QStringLiteral("Tick-Tock"));
        QCOMPARE(group.readEntry("X-KDE-Weight", 0), 200);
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
