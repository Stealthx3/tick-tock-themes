// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Colors & Themes → Tick-Tock Sounds, driven as System
// Settings drives it (docs/settings-map.md): values go through themes'
// installed schema, its [Sound] group only, and reach ticktockrc on Apply;
// Defaults leaves [Theme] and [Animation] alone; each sound plays at the
// page's level; the page loads.

#include <KPluginMetaData>
#include <KQuickConfigModule>
#include <KQuickConfigModuleLoader>
#include <QDir>
#include <QFile>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <functional>

#include "accessible_audit.h"

class SettingsSoundsTest : public QObject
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
        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("config.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(THEMES_KCFG), m_data.filePath(QStringLiteral("config.kcfg/ticktock-themes.kcfg"))));
        qputenv("XDG_DATA_DIRS", m_data.path().toLocal8Bit());
        // A theme and an old speed already chosen: this page must not touch them.
        QFile seed(m_config.filePath(QStringLiteral("ticktockrc")));
        QVERIFY(seed.open(QIODevice::WriteOnly));
        seed.write("[Animation]\nAllEffects=slower\n\n[Theme]\nName=petal\nSource=plasma\n");
        seed.close();

        m_engine = std::make_shared<QQmlEngine>();
        m_engine->addImportPath(QStringLiteral(QML_IMPORT_DIR)); // the sound preview's org.ticktock.themes
        const KPluginMetaData data(QStringLiteral(SOUNDS_KCM));
        QVERIFY2(data.isValid(), SOUNDS_KCM);
        QCOMPARE(data.value(QStringLiteral("X-KDE-System-Settings-Parent-Category")), QStringLiteral("ticktock"));
        QCOMPARE(data.name(), QStringLiteral("Tick-Tock Sounds"));
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {}, m_engine);
        QVERIFY2(result, qPrintable(result.errorString));
        m_module = result.plugin;
        m_module->load();
    }

    void onlyTheSoundGroup()
    {
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QVERIFY(themes);
        QVERIFY(themes->property("AllSounds").isValid());
        QVERIFY(themes->property("ThemeSounds").isValid());
        QVERIFY(!themes->property("Source").isValid());
        QVERIFY(!themes->property("Name").isValid());
        QVERIFY(!themes->property("AppColors").isValid());
        QVERIFY(!themes->property("AllEffects").isValid());
    }

    void changesReachTheFileOnApply()
    {
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QCOMPARE(themes->property("PiesVolume").toDouble(), 1.0);
        QVERIFY(!m_module->needsSave());
        themes->setProperty("PiesVolume", 0.3);
        QVERIFY(m_module->needsSave());
        QVERIFY2(!rc().contains("PiesVolume"), rc().constData()); // not before Apply
        m_module->save();
        QVERIFY2(rc().contains("[Sound]") && rc().contains("PiesVolume=0.3"), rc().constData());
        QVERIFY(!m_module->needsSave());
    }

    void defaultsLeaveTheRestAlone()
    {
        m_module->defaults();
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QCOMPARE(themes->property("PiesVolume").toDouble(), 1.0);
        QVERIFY(m_module->needsSave());
        m_module->save();
        QVERIFY2(!rc().contains("PiesVolume=0.3"), rc().constData());
        QVERIFY2(rc().contains("AllEffects=slower") && rc().contains("Name=petal") && rc().contains("Source=plasma"), rc().constData());
    }

    void thePageLoads()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY2(page, qPrintable(m_module->errorString()));
        // With a level for each sound shown, so the audit sees those rows
        // too (audit TH-14: all eleven sliders were unnamed, and hidden here).
        QQuickItem *showLevels = nullptr;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            // The CheckBox itself, not its label (which carries the same text).
            if (item->inherits("QQuickCheckBox") && item->property("text").toString() == QLatin1String("Show a level for each sound"))
                showLevels = item;
            for (QQuickItem *child : item->childItems())
                find(child);
        };
        find(page);
        QVERIFY(showLevels);
        showLevels->setProperty("checked", true);
        QStringList sliderNames;
        std::function<void(QQuickItem *)> sliders = [&](QQuickItem *item) {
            if (item->inherits("QQuickSlider"))
                sliderNames << QQmlProperty::read(item, QStringLiteral("Accessible.name"), qmlContext(item)).toString();
            for (QQuickItem *child : item->childItems())
                sliders(child);
        };
        sliders(page);
        QVERIFY2(sliderNames.size() >= 13, qPrintable(sliderNames.join(QLatin1Char('|'))));
        QVERIFY2(!sliderNames.contains(QString()), qPrintable(sliderNames.join(QLatin1Char('|'))));
        QCOMPARE(QSet<QString>(sliderNames.begin(), sliderNames.end()).size(), sliderNames.size());
        // Each sound has a play button at the level on the page, before Apply
        // (audit TH-16): set Opening's level, press its button, and the theme's
        // open sound plays at All sounds x Pies x that level.
        QObject *themes = nullptr;
        QMetaObject::invokeMethod(m_module, "settings", Q_RETURN_ARG(QObject *, themes), Q_ARG(QString, QStringLiteral("ticktock-themes.kcfg")));
        QVERIFY(themes);
        themes->setProperty("OpenLevel", 0.5);
        themes->setProperty("PiesVolume", 0.5);
        QQuickItem *play = nullptr;
        std::function<void(QQuickItem *)> findPlay = [&](QQuickItem *item) {
            if (item->inherits("QQuickToolButton") && item->property("text").toString() == QLatin1String("Play Opening a pie"))
                play = item;
            for (QQuickItem *child : item->childItems())
                findPlay(child);
        };
        QTRY_VERIFY((findPlay(page), play != nullptr));
        QObject *player = play->findChild<QObject *>(QStringLiteral("soundPreviewPlayer"));
        QVERIFY(player);
        QSignalSpy played(player, SIGNAL(played(QString, QUrl, qreal, bool)));
        QMetaObject::invokeMethod(play, "clicked");
        QCOMPARE(played.size(), 1);
        QCOMPARE(played.at(0).at(0).toString(), QStringLiteral("open"));
        // The theme's own mix times the page's 0.25: a quarter of the theme's.
        QVERIFY2(played.at(0).at(2).toReal() > 0 && played.at(0).at(2).toReal() <= 0.25 + 1e-6, qPrintable(QString::number(played.at(0).at(2).toReal())));
        m_module->load();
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
            window.resize(720, 1000);
            window.setColor(Qt::white);
            page->setParentItem(window.contentItem());
            page->setSize(QSizeF(window.width(), window.height()));
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(300);
            window.grabWindow().save(QString::fromLocal8Bit(dir) + QStringLiteral("/kcm-sounds.png"));
            page->setParentItem(nullptr);
        }
    }
};

QTEST_MAIN(SettingsSoundsTest)
#include "settings_sounds_test.moc"
