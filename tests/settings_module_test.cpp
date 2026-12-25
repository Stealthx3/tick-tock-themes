// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Appearance & Style → Pie Animations (plugin id
// kcm_ticktock_look), driven as System Settings drives it
// (docs/settings-map.md): each effect's speed goes through its owner's
// installed schema and reaches ticktockrc only on Apply; Defaults restores the
// schemas' defaults; the global speed is Plasma's, linked and never written
// here; the page loads.

#include <KPluginMetaData>
#include <KQuickConfigModule>
#include <KQuickConfigModuleLoader>
#include <QDir>
#include <QFile>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <QSet>
#include <QQmlProperty>
#include <QQmlContext>
#include "accessible_audit.h"

class SettingsModuleTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config, m_data;
    std::shared_ptr<QQmlEngine> m_engine;
    KQuickConfigModule *m_module = nullptr;

    QByteArray rc() const
    {
        QFile f(m_config.filePath(QStringLiteral("ticktockrc")));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    QObject *settings(const QString &schema)
    {
        QObject *map = nullptr;
        QMetaObject::invokeMethod(m_module, "settings", Q_RETURN_ARG(QObject *, map), Q_ARG(QString, schema));
        return map;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid() && m_data.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        // Installed schemas: themes' own and a stand-in for the pie engine's.
        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("config.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(THEMES_KCFG), m_data.filePath(QStringLiteral("config.kcfg/ticktock-themes.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_NOTIFICATIONS_KCFG), m_data.filePath(QStringLiteral("config.kcfg/notificationssettings.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_TABLE_KCFG), m_data.filePath(QStringLiteral("config.kcfg/table.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_PIE_KCFG), m_data.filePath(QStringLiteral("config.kcfg/ticktock-pie.kcfg"))));
        qputenv("XDG_DATA_DIRS", m_data.path().toLocal8Bit());

        m_engine = std::make_shared<QQmlEngine>();
        m_engine->addImportPath(QStringLiteral(QML_IMPORT_DIR)); // the sound preview's org.ticktock.themes
        const KPluginMetaData data(QStringLiteral(LOOK_KCM));
        QVERIFY2(data.isValid(), LOOK_KCM);
        QCOMPARE(data.value(QStringLiteral("X-KDE-System-Settings-Parent-Category")), QStringLiteral("appearance"));
        QCOMPARE(data.name(), QStringLiteral("Pie Animations"));
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {}, m_engine);
        QVERIFY2(result, qPrintable(result.errorString));
        m_module = result.plugin;
        m_module->load();
    }

    void schemasThatAreMissingAreNamed()
    {
        const QStringList missing = m_module->property("missingSchemas").toStringList();
        QVERIFY(!missing.contains(QStringLiteral("ticktock-pie.kcfg")));
        QVERIFY(missing.contains(QStringLiteral("windowssettings.kcfg")));
    }

    void changesReachTheFileOnApply()
    {
        QObject *pie = settings(QStringLiteral("ticktock-pie.kcfg"));
        QVERIFY(pie);
        QCOMPARE(pie->property("OpeningSpeed").toString(), QString());
        QVERIFY(!m_module->needsSave());
        pie->setProperty("OpeningSpeed", QStringLiteral("fast"));
        QVERIFY(m_module->needsSave());
        QVERIFY2(!rc().contains("OpeningSpeed"), rc().constData()); // not before Apply
        m_module->save();
        QVERIFY2(rc().contains("[Pie]") && rc().contains("OpeningSpeed=fast"), rc().constData());
        QVERIFY(!m_module->needsSave());
    }

    // The Table's two speeds are set here; its other settings are not.
    void theTablesSpeedsAreHere()
    {
        QObject *table = settings(QStringLiteral("table.kcfg"));
        QVERIFY(table);
        QVERIFY(table->property("WidgetOverlaySpeed").isValid());
        QVERIFY(table->property("WallpaperChangeSpeed").isValid());
        QVERIFY(!table->property("WallpaperPerDesktop").isValid());
        table->setProperty("WidgetOverlaySpeed", QStringLiteral("slow"));
        m_module->save();
        QVERIFY2(rc().contains("[Table]") && rc().contains("WidgetOverlaySpeed=slow"), rc().constData());
    }

    // The global speed is Plasma's (maintainer, 2026-12-25): themes' schema
    // is not loaded, so neither [Animation] nor [Sound] nor [Theme] is
    // written from here, and the page links to Plasma's Animations.
    void theGlobalSpeedIsPlasmas()
    {
        QVERIFY(!settings(QStringLiteral("ticktock-themes.kcfg")));
        QObject *pie = settings(QStringLiteral("ticktock-pie.kcfg"));
        QVERIFY(pie);
        QVERIFY(!pie->property("AllEffects").isValid());
        pie->setProperty("OpeningSpeed", QStringLiteral("faster"));
        m_module->save();
        QVERIFY2(!rc().contains("AllEffects") && !rc().contains("[Sound]") && !rc().contains("[Theme]"), rc().constData());
        // Its subgroup is not in the map, and nothing lands in a top-level [Zoom].
        QVERIFY(!pie->property("Home").isValid());
        QVERIFY2(!rc().contains("[Zoom]"), rc().constData());
        QVERIFY2(rc().contains("[Pie]") && rc().contains("OpeningSpeed=faster"), rc().constData());
        QQuickItem *page = m_module->mainUi();
        QVERIFY2(page, qPrintable(m_module->errorString()));
        bool linked = false;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            linked = linked || (item->inherits("QQuickButton") && item->property("text").toString() == QStringLiteral("Animations…"));
            for (QQuickItem *child : item->childItems())
                find(child);
        };
        find(page);
        QVERIFY(linked);
    }

    void notificationSpeeds()
    {
        QObject *n = settings(QStringLiteral("notificationssettings.kcfg"));
        QVERIFY(n);
        n->setProperty("RecallSpeed", QStringLiteral("slow"));
        m_module->save();
        QVERIFY2(rc().contains("[Notifications]") && rc().contains("RecallSpeed=slow"), rc().constData());
        // Only the speeds of other components are here: Defaults and Apply
        // cannot reset their other settings.
        QVERIFY(!n->property("HideDelay").isValid());
    }

    void defaultsAreTheSchemas()
    {
        m_module->defaults();
        QObject *pie = settings(QStringLiteral("ticktock-pie.kcfg"));
        QCOMPARE(pie->property("OpeningSpeed").toString(), QString());
        QVERIFY(m_module->needsSave());
        m_module->save();
        QVERIFY2(!rc().contains("OpeningSpeed=faster"), rc().constData());
    }

    // The speeds offered (maintainer, 2026-12-16): Disabled, 0.5x, 1x, 1.5x,
    // 2x, stored under the names they always had; an old stored slow is 0.5x.
    void speedsAreNumbers()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY2(page, qPrintable(m_module->errorString()));
        QHash<QString, QQuickItem *> boxes;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            if (item->inherits("QQuickComboBox") && !item->objectName().isEmpty())
                boxes.insert(item->objectName(), item);
            for (QQuickItem *child : item->childItems())
                find(child);
        };
        find(page);
        // No All effects box: that speed is Plasma's.
        QVERIFY(!boxes.contains(QStringLiteral("AllEffects")));
        QQuickItem *opening = boxes.value(QStringLiteral("OpeningSpeed"));
        QVERIFY(opening);
        const auto texts = [](QQuickItem *box) {
            QStringList out;
            for (int i = 0; i < box->property("count").toInt(); ++i) {
                QString text;
                QMetaObject::invokeMethod(box, "textAt", Q_RETURN_ARG(QString, text), Q_ARG(int, i));
                out << text;
            }
            return out;
        };
        const QLocale here;
        const QString x = QStringLiteral("×");
        const QStringList steps{QStringLiteral("Disabled"), here.toString(0.5, 'f', 1) + x, QStringLiteral("1×"), here.toString(1.5, 'f', 1) + x, QStringLiteral("2×")};
        QCOMPARE(texts(opening), QStringList{QStringLiteral("Same as Plasma's speed")} + steps);
        const auto words = [](QQuickItem *box) {
            return QQmlProperty::read(box, QStringLiteral("Accessible.description"), qmlContext(box)).toString();
        };

        // Each step is stored under its name, and read back as itself.
        QObject *pie = settings(QStringLiteral("ticktock-pie.kcfg"));
        const QStringList names{QStringLiteral("off"), QStringLiteral("slower"), QStringLiteral("standard"), QStringLiteral("fast"), QStringLiteral("faster")};
        const QStringList spoken{QString(), QStringLiteral("half speed"), QStringLiteral("normal speed"), QStringLiteral("one and a half times the speed"), QStringLiteral("double speed")};
        for (int i = 0; i < names.size(); ++i) {
            QMetaObject::invokeMethod(opening, "activated", Q_ARG(int, i + 1));
            QCOMPARE(pie->property("OpeningSpeed").toString(), names.at(i));
            QCOMPARE(opening->property("currentIndex").toInt(), i + 1);
            QCOMPARE(words(opening), spoken.at(i));
        }
        QMetaObject::invokeMethod(opening, "activated", Q_ARG(int, 0));
        QCOMPARE(pie->property("OpeningSpeed").toString(), QString());
        QCOMPARE(opening->property("currentIndex").toInt(), 0);

        // An old stored slow is shown as 0.5x, and looking changes nothing.
        pie->setProperty("OpeningSpeed", QStringLiteral("slow"));
        QCOMPARE(opening->property("currentIndex").toInt(), 2);
        QCOMPARE(pie->property("OpeningSpeed").toString(), QStringLiteral("slow"));

        // The person's own number format.
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        QVariant german;
        const bool asked = QMetaObject::invokeMethod(page, "times", Q_RETURN_ARG(QVariant, german), Q_ARG(QVariant, 1.5));
        QLocale::setDefault(here);
        QVERIFY(asked);
        QCOMPARE(german.toString(), QStringLiteral("1,5×"));

        m_module->defaults();
        m_module->save();
        QCOMPARE(opening->property("currentIndex").toInt(), 0); // follows Plasma's
    }

    void thePageLoads()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY2(page, qPrintable(m_module->errorString()));
        if (AccessibleAudit::applies()) {
            int seen = 0;
            const QStringList unnamed = AccessibleAudit::unnamed(page, &seen);
            QVERIFY2(seen > 0, "no interactive items on the accessibility bus");
            QVERIFY2(unnamed.isEmpty(), qPrintable(QStringLiteral("unnamed: ") + unnamed.join(QStringLiteral("; "))));
        }
        // To look at it: TICKTOCK_THEMES_SNAPSHOT_DIR=<dir> saves the page.
        const QByteArray dir = qgetenv("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (!dir.isEmpty()) {
            QQuickWindow window;
            window.resize(720, 900);
            window.setColor(Qt::white);
            page->setParentItem(window.contentItem());
            page->setSize(QSizeF(window.width(), window.height()));
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(300);
            window.grabWindow().save(QString::fromLocal8Bit(dir) + QStringLiteral("/kcm-pie-animations.png"));
            page->setParentItem(nullptr);
        }
    }
};

QTEST_MAIN(SettingsModuleTest)
#include "settings_module_test.moc"
