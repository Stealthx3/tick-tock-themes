// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Pies, driven as System Settings drives it
// (docs/settings-map.md): the context menu style and classic-list apps go
// through context pies' schema, remembered pie sizes ([Pie][Zoom], a
// subgroup) are forgotten with KConfigGroup on Apply, and the home pie's
// layout is restored to its schema's default.

#include <KPluginMetaData>
#include <KQuickConfigModule>
#include <KQuickConfigModuleLoader>
#include <QDir>
#include <QFile>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

class SettingsPiesTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config, m_data;
    std::shared_ptr<QQmlEngine> m_engine;
    KQuickConfigModule *m_module = nullptr;

    QString rcPath() const
    {
        return m_config.filePath(QStringLiteral("ticktockrc"));
    }
    QByteArray rc() const
    {
        QFile f(rcPath());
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
        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("config.kcfg"))));
        for (const auto &[from, to] : {std::pair{STUB_MENUS_KCFG, "contextmenusettings.kcfg"},
                                       std::pair{STUB_HOME_KCFG, "homesettings.kcfg"},
                                       std::pair{STUB_PIE_KCFG, "ticktock-pie.kcfg"}})
            QVERIFY(QFile::copy(QString::fromUtf8(from), m_data.filePath(QLatin1String("config.kcfg/") + QLatin1String(to))));
        qputenv("XDG_DATA_DIRS", m_data.path().toLocal8Bit());
        // Two pies already have a remembered size, and one other setting.
        QFile seed(rcPath());
        QVERIFY(seed.open(QIODevice::WriteOnly));
        seed.write("[Pie]\nOpeningSpeed=fast\n\n[Pie][Zoom]\nhome=1.5\ntable=0.8\n");
        seed.close();

        m_engine = std::make_shared<QQmlEngine>();
        const KPluginMetaData data(QStringLiteral(PIES_KCM));
        QVERIFY2(data.isValid(), PIES_KCM);
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {}, m_engine);
        QVERIFY2(result, qPrintable(result.errorString));
        m_module = result.plugin;
        m_module->load();
    }

    void contextMenus()
    {
        QObject *menus = settings(QStringLiteral("contextmenusettings.kcfg"));
        QVERIFY(menus);
        QCOMPARE(menus->property("Style").toInt(), 0); // pie
        menus->setProperty("Style", 1);
        menus->setProperty("ListApps", QStringList({QStringLiteral("org.kde.kate")}));
        QVERIFY(m_module->needsSave());
        m_module->save();
        QVERIFY2(rc().contains("[ContextMenus]") && rc().contains("Style=list") && rc().contains("ListApps=org.kde.kate"), rc().constData());
    }

    void forgetRememberedSizesOnApply()
    {
        QCOMPARE(m_module->property("rememberedZooms").toInt(), 2);
        m_module->setProperty("forgetZooms", true);
        QVERIFY(m_module->needsSave());
        QVERIFY(rc().contains("home=1.5")); // not before Apply
        m_module->save();
        QVERIFY2(!rc().contains("[Pie][Zoom]") && !rc().contains("home=1.5"), rc().constData());
        QVERIFY2(rc().contains("OpeningSpeed=fast"), rc().constData()); // the rest of [Pie] stays
        QCOMPARE(m_module->property("rememberedZooms").toInt(), 0);
        QVERIFY(!m_module->needsSave());
    }

    void restoreTheHomeSlices()
    {
        QObject *home = settings(QStringLiteral("homesettings.kcfg"));
        QVERIFY(home);
        home->setProperty("Slices", QStringList({QStringLiteral("builtin:power"), QStringLiteral("builtin:settings")}));
        m_module->save();
        QVERIFY2(rc().contains("Slices=builtin:power,builtin:settings"), rc().constData());
        QMetaObject::invokeMethod(m_module, "resetToDefault", Q_ARG(QString, QStringLiteral("homesettings.kcfg")), Q_ARG(QString, QStringLiteral("Slices")));
        QCOMPARE(home->property("Slices").toStringList().size(), 8);
        QVERIFY(m_module->needsSave());
        m_module->save();
        QVERIFY2(!rc().contains("Slices="), rc().constData()); // the default is not written
    }

    void thePageLoads()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY2(page, qPrintable(m_module->errorString()));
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
            window.grabWindow().save(QString::fromLocal8Bit(dir) + QStringLiteral("/kcm-pies.png"));
            page->setParentItem(nullptr);
        }
    }
};

QTEST_MAIN(SettingsPiesTest)
#include "settings_pies_test.moc"
