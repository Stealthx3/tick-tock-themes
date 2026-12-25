// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Apps & Windows → Tick-Tock Notifications, → Workspace → Table and
// → Input & Output → Pie input, driven as System Settings drives them: each writes its owner's group through the
// owner's schema on Apply, and its page loads.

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

#include "accessible_audit.h"

class SettingsSmallModulesTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config, m_data;
    std::shared_ptr<QQmlEngine> m_engine;

    QByteArray rc() const
    {
        QFile f(m_config.filePath(QStringLiteral("ticktockrc")));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }
    KQuickConfigModule *load(const char *plugin)
    {
        const KPluginMetaData data(QString::fromUtf8(plugin));
        if (!data.isValid())
            return nullptr;
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {}, m_engine);
        if (!result)
            qWarning("%s", qPrintable(result.errorString));
        if (result.plugin)
            result.plugin->load();
        return result.plugin;
    }
    QObject *settings(KQuickConfigModule *m, const char *schema)
    {
        QObject *map = nullptr;
        QMetaObject::invokeMethod(m, "settings", Q_RETURN_ARG(QObject *, map), Q_ARG(QString, QString::fromUtf8(schema)));
        return map;
    }
    void snapshot(KQuickConfigModule *m, const QString &name)
    {
        QQuickItem *page = m->mainUi();
        QVERIFY2(page, qPrintable(m->errorString()));
        if (AccessibleAudit::applies()) {
            int seen = 0;
            const QStringList unnamed = AccessibleAudit::unnamed(page, &seen);
            QVERIFY2(seen > 0, "no interactive items on the accessibility bus");
            QVERIFY2(unnamed.isEmpty(), qPrintable(QStringLiteral("unnamed: ") + unnamed.join(QStringLiteral("; "))));
        }
        const QByteArray dir = qgetenv("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (dir.isEmpty())
            return;
        QQuickWindow window;
        window.resize(720, 500);
        window.setColor(Qt::white);
        page->setParentItem(window.contentItem());
        page->setSize(QSizeF(window.width(), window.height()));
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::qWait(300);
        window.grabWindow().save(QString::fromLocal8Bit(dir) + QLatin1Char('/') + name);
        page->setParentItem(nullptr);
    }

    /// Whether a page shows a control or label with this text.
    static bool offers(QQuickItem *item, const QString &text)
    {
        if (item->property("text").toString() == text)
            return true;
        const auto children = item->childItems();
        for (QQuickItem *child : children) {
            if (offers(child, text))
                return true;
        }
        return false;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid() && m_data.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("config.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_NOTIFICATIONS_KCFG), m_data.filePath(QStringLiteral("config.kcfg/notificationssettings.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_TABLE_KCFG), m_data.filePath(QStringLiteral("config.kcfg/table.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_INPUT_KCFG), m_data.filePath(QStringLiteral("config.kcfg/ticktock-input.kcfg"))));
        qputenv("XDG_DATA_DIRS", m_data.path().toLocal8Bit());
        m_engine = std::make_shared<QQmlEngine>();
    }

    void notifications()
    {
        // Tick-Tock Notifications (2026-12-25): only what Plasma's own page
        // has no setting for. The hide delay for every app, Do not disturb
        // and muting are Plasma's, linked from here.
        {
            QFile f(m_config.filePath(QStringLiteral("ticktockrc")));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("[Notifications]\nHideDelay=8\nDoNotDisturb=true\n\n[Notifications][Applications][Walk test]\nMute=true\n");
        }
        KQuickConfigModule *m = load(NOTIFICATIONS_KCM);
        QVERIFY(m);
        QCOMPARE(KPluginMetaData(QStringLiteral(NOTIFICATIONS_KCM)).value(QStringLiteral("X-KDE-System-Settings-Parent-Category")), QStringLiteral("applications"));
        QObject *n = settings(m, "notificationssettings.kcfg");
        QVERIFY(n);
        QVERIFY(!n->property("HideDelay").isValid());
        QVERIFY(!n->property("DoNotDisturb").isValid());
        n->setProperty("DoNotDisturbHours", QStringLiteral("22:00-07:00"));
        m->save();
        QVERIFY2(rc().contains("[Notifications]") && rc().contains("DoNotDisturbHours=22:00-07:00"), rc().constData());
        // Per-app delays: staged, written on Apply, other keys kept.
        QMetaObject::invokeMethod(m, "setAppDelay", Q_ARG(QString, QStringLiteral("org.kde.kate")), Q_ARG(QString, QStringLiteral("30")));
        QVERIFY(m->needsSave());
        QVERIFY(!rc().contains("org.kde.kate"));
        m->save();
        QVERIFY2(rc().contains("[Notifications][Applications][org.kde.kate]") && rc().contains("HideDelay=30"), rc().constData());
        QCOMPARE(m->property("appDelays").toList().size(), 1);
        QMetaObject::invokeMethod(m, "setAppDelay", Q_ARG(QString, QStringLiteral("org.kde.kate")), Q_ARG(QString, QString()));
        m->save();
        QVERIFY2(!rc().contains("HideDelay=30"), rc().constData());
        // Defaults clears the hours and the per-app delays, never the moved
        // keys (tick-tock-notifications copies them into Plasma's once).
        m->defaults();
        m->save();
        QVERIFY2(!rc().contains("DoNotDisturbHours=22"), rc().constData());
        QVERIFY2(rc().contains("HideDelay=8") && rc().contains("DoNotDisturb=true") && rc().contains("Mute=true"), rc().constData());
        QQuickItem *page = m->mainUi();
        QVERIFY2(page, qPrintable(m->errorString()));
        QVERIFY(offers(page, QStringLiteral("Notifications…")));
        QVERIFY(!offers(page, QStringLiteral("Walk test")));
        snapshot(m, QStringLiteral("kcm-notifications.png"));
    }

    void table()
    {
        KQuickConfigModule *m = load(TABLE_KCM);
        QVERIFY(m);
        QObject *t = settings(m, "table.kcfg");
        QVERIFY(t);
        QCOMPARE(t->property("WallpaperPerDesktop").toBool(), false);
        t->setProperty("WallpaperPerDesktop", true);
        // One shared Table card (C-01): per screen by default.
        QCOMPARE(t->property("TableCardShared").toBool(), false);
        t->setProperty("TableCardShared", true);
        m->save();
        QVERIFY2(rc().contains("[Table]") && rc().contains("WallpaperPerDesktop=true") && rc().contains("TableCardShared=true"), rc().constData());
        // The overlay's summons are no longer here (2026-12-25): the key is
        // Plasma's shortcut, the slice and gesture are on Pie input.
        QQuickItem *page = m->mainUi();
        QVERIFY2(page, qPrintable(m->errorString()));
        QVERIFY(!offers(page, QStringLiteral("A four-finger pinch out")));
        QVERIFY(!offers(page, QStringLiteral("The keyboard shortcut")));
        QVERIFY(offers(page, QStringLiteral("Shortcuts…")));
        snapshot(m, QStringLiteral("kcm-table.png"));
    }

    void pieInput()
    {
        KQuickConfigModule *m = load(INPUT_KCM);
        QVERIFY(m);
        QObject *input = settings(m, "ticktock-input.kcfg");
        QObject *t = settings(m, "table.kcfg");
        QVERIFY(input && t);
        QCOMPARE(input->property("ZoomPinch").toBool(), true);
        input->setProperty("ZoomPinch", false);
        QCOMPARE(t->property("OverlaySummonGesture").toBool(), true);
        t->setProperty("OverlaySummonGesture", false);
        m->save();
        QVERIFY2(rc().contains("[Input]") && rc().contains("ZoomPinch=false") && rc().contains("OverlaySummonGesture=false"), rc().constData());
        QQuickItem *page = m->mainUi();
        QVERIFY2(page, qPrintable(m->errorString()));
        for (const char *text : {"Ctrl and the scroll wheel", "A pinch (touchpad or touch screen)", "Ctrl with plus and minus",
                                 "The Table pie's Widgets slice", "A four-finger pinch out", "Shortcuts…"})
            QVERIFY2(offers(page, QString::fromUtf8(text)), text);
        snapshot(m, QStringLiteral("kcm-input.png"));
    }
};

QTEST_MAIN(SettingsSmallModulesTest)
#include "settings_small_modules_test.moc"
