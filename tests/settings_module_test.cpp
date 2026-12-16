// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → Look and Sound, driven as System Settings
// drives it (docs/settings-map.md): values go through each owner's installed
// schema and reach ticktockrc only on Apply; Defaults restores the schemas'
// defaults; [Animation] AllEffects is written only through themes' schema;
// the page loads.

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

    QTemporaryDir m_config, m_data, m_state;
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
        // Applying a theme's app colors runs a stub here, never the real
        // plasma-apply-colorscheme; its record goes to a private state folder.
        QVERIFY(m_state.isValid());
        qputenv("XDG_STATE_HOME", m_state.path().toLocal8Bit());
        QFile stub(m_state.filePath(QStringLiteral("apply-colorscheme")));
        QVERIFY(stub.open(QIODevice::WriteOnly));
        stub.write(QStringLiteral("#!/bin/sh\nprintf '[General]\\nColorScheme=%s\\n' \"$1\" > '%1'\necho \"$1\" >> '%2'\n")
                       .arg(m_config.filePath(QStringLiteral("kdeglobals")), m_state.filePath(QStringLiteral("applied.log")))
                       .toUtf8());
        stub.close();
        QVERIFY(stub.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("TICKTOCK_APPLY_COLORSCHEME", stub.fileName().toLocal8Bit());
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
        QCOMPARE(data.value(QStringLiteral("X-KDE-System-Settings-Parent-Category")), QStringLiteral("ticktock"));
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {}, m_engine);
        QVERIFY2(result, qPrintable(result.errorString));
        m_module = result.plugin;
        m_module->load();
    }

    void schemasThatAreMissingAreNamed()
    {
        const QStringList missing = m_module->property("missingSchemas").toStringList();
        QVERIFY(!missing.contains(QStringLiteral("ticktock-themes.kcfg")));
        QVERIFY(!missing.contains(QStringLiteral("ticktock-pie.kcfg")));
        QVERIFY(missing.contains(QStringLiteral("windowssettings.kcfg")));
    }

    void changesReachTheFileOnApply()
    {
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QVERIFY(themes);
        QCOMPARE(themes->property("FeedbackVolume").toDouble(), 1.0);
        QVERIFY(!m_module->needsSave());
        themes->setProperty("FeedbackVolume", 0.3);
        QVERIFY(m_module->needsSave());
        QVERIFY2(!rc().contains("FeedbackVolume"), rc().constData()); // not before Apply
        m_module->save();
        QVERIFY2(rc().contains("[Sound]") && rc().contains("FeedbackVolume=0.3"), rc().constData());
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

    void theSharedSpeedIsThemes()
    {
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QObject *pie = settings(QStringLiteral("ticktock-pie.kcfg"));
        QVERIFY(themes && pie);
        themes->setProperty("AllEffects", 4); // slow
        pie->setProperty("OpeningSpeed", QStringLiteral("faster"));
        m_module->save();
        // The engine's schema declares AllEffects too, but does not write it.
        QVERIFY2(rc().contains("AllEffects=slow"), rc().constData());
        // Its subgroup is not in the map, and nothing lands in a top-level [Zoom].
        QVERIFY(!pie->property("Home").isValid());
        QVERIFY2(!rc().contains("[Zoom]"), rc().constData());
        QVERIFY2(rc().contains("[Pie]") && rc().contains("OpeningSpeed=faster"), rc().constData());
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
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QCOMPARE(themes->property("FeedbackVolume").toDouble(), 1.0);
        QCOMPARE(themes->property("AllEffects").toInt(), 3); // standard
        QVERIFY(m_module->needsSave());
        m_module->save();
        QVERIFY2(!rc().contains("FeedbackVolume=0.3"), rc().constData());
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
        QQuickItem *all = boxes.value(QStringLiteral("AllEffects"));
        QQuickItem *opening = boxes.value(QStringLiteral("OpeningSpeed"));
        QVERIFY(all && opening);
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
        QCOMPARE(texts(all), steps);
        QCOMPARE(texts(opening), QStringList{QStringLiteral("Same as all effects")} + steps);
        const auto words = [](QQuickItem *box) {
            return QQmlProperty::read(box, QStringLiteral("Accessible.description"), qmlContext(box)).toString();
        };

        // Each step is stored under its name, and read back as itself.
        QObject *themes = settings(QStringLiteral("ticktock-themes.kcfg"));
        QObject *pie = settings(QStringLiteral("ticktock-pie.kcfg"));
        const QStringList names{QStringLiteral("off"), QStringLiteral("slower"), QStringLiteral("standard"), QStringLiteral("fast"), QStringLiteral("faster")};
        const QStringList spoken{QString(), QStringLiteral("half speed"), QStringLiteral("normal speed"), QStringLiteral("one and a half times the speed"), QStringLiteral("double speed")};
        const QStringList stored{QStringLiteral("off"), QStringLiteral("faster"), QStringLiteral("fast"), QStringLiteral("standard"), QStringLiteral("slow"), QStringLiteral("slower")};
        for (int i = 0; i < names.size(); ++i) {
            QMetaObject::invokeMethod(all, "activated", Q_ARG(int, i));
            QCOMPARE(themes->property("AllEffects").toInt(), stored.indexOf(names.at(i)));
            QCOMPARE(all->property("currentIndex").toInt(), i);
            QCOMPARE(words(all), spoken.at(i));
            QMetaObject::invokeMethod(opening, "activated", Q_ARG(int, i + 1));
            QCOMPARE(pie->property("OpeningSpeed").toString(), names.at(i));
            QCOMPARE(opening->property("currentIndex").toInt(), i + 1);
        }
        QMetaObject::invokeMethod(opening, "activated", Q_ARG(int, 0));
        QCOMPARE(pie->property("OpeningSpeed").toString(), QString());
        QCOMPARE(opening->property("currentIndex").toInt(), 0);

        // An old stored slow is shown as 0.5x, and looking changes nothing.
        themes->setProperty("AllEffects", int(stored.indexOf(QStringLiteral("slow"))));
        pie->setProperty("OpeningSpeed", QStringLiteral("slow"));
        QCOMPARE(all->property("currentIndex").toInt(), 1);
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
        QCOMPARE(all->property("currentIndex").toInt(), 2); // 1x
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
            window.resize(720, 1100);
            window.setColor(Qt::white);
            page->setParentItem(window.contentItem());
            page->setSize(QSizeF(window.width(), window.height()));
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(300);
            window.grabWindow().save(QString::fromLocal8Bit(dir) + QStringLiteral("/kcm-look.png"));
            page->setParentItem(nullptr);
        }
    }

    // "Ember's app icons" (theme format "icons"): a box that is on by default,
    // named after the theme, and hidden where the theme is Plasma's.
    void theAppIconsSwitch()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY(page);
        QObject *themes = nullptr;
        QMetaObject::invokeMethod(m_module, "settings", Q_RETURN_ARG(QObject *, themes), Q_ARG(QString, QStringLiteral("ticktock-themes.kcfg")));
        QVERIFY(themes);
        QQuickItem *box = nullptr;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            if (item->inherits("QQuickCheckBox") && item->property("text").toString() == QLatin1String("Ember's app icons"))
                box = item;
            const QList<QQuickItem *> children = item->childItems();
            for (QQuickItem *child : children)
                find(child);
        };
        find(page);
        QVERIFY(box);
        QVERIFY(box->property("checked").toBool());
        QMetaObject::invokeMethod(box, "toggle");
        QMetaObject::invokeMethod(box, "toggled");
        QCOMPARE(themes->property("AppIcons").toBool(), false);
        themes->setProperty("AppIcons", true);
        QTRY_VERIFY(box->property("checked").toBool());
        const QVariant source = themes->property("Source");
        themes->setProperty("Source", 1);
        QVERIFY(!box->property("visible").toBool());
        themes->setProperty("Source", source);
    }

    // Ember asks apps for dark colors (theme format "appearance"): the page
    // shows the box and hands the module Ember's scheme. Applied when the
    // person changes the theme or the box and applies, never on a load;
    // restored on a switch to the Plasma theme.
    void appColorsApplyOnAPick()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY(page);
        QTRY_COMPARE(m_module->property("appColorScheme").toString(), QStringLiteral("TickTockEmber"));
        QQuickItem *box = nullptr;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            if (item->inherits("QQuickCheckBox") && item->property("text").toString() == QLatin1String("Ember also sets dark colors for apps"))
                box = item;
            for (QQuickItem *child : item->childItems())
                find(child);
        };
        find(page);
        QVERIFY(box);
        QVERIFY(box->property("checked").toBool());
        const auto calls = [&] {
            QFile log(m_state.filePath(QStringLiteral("applied.log")));
            return log.open(QIODevice::ReadOnly) ? QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts) : QStringList();
        };
        QObject *themes = nullptr;
        QMetaObject::invokeMethod(m_module, "settings", Q_RETURN_ARG(QObject *, themes), Q_ARG(QString, QStringLiteral("ticktock-themes.kcfg")));
        QVERIFY(themes);
        m_module->load();
        QVERIFY(calls().isEmpty()); // a load applies nothing
        themes->setProperty("AppColors", false);
        m_module->save();
        QVERIFY(calls().isEmpty()); // off, and nothing applied before: nothing to do
        themes->setProperty("AppColors", true);
        m_module->save();
        QCOMPARE(calls(), QStringList{QStringLiteral("TickTockEmber")});
        m_module->save();
        QCOMPARE(calls().size(), 1); // no change: not applied again
        themes->setProperty("Source", 1); // the Plasma theme
        m_module->save();
        QCOMPARE(calls(), (QStringList{QStringLiteral("TickTockEmber"), QStringLiteral("BreezeLight")}));
        themes->setProperty("Source", 0);
        themes->setProperty("AppColors", false);
        m_module->save();
        QCOMPARE(calls().size(), 2);
    }
};

QTEST_MAIN(SettingsModuleTest)
#include "settings_module_test.moc"
