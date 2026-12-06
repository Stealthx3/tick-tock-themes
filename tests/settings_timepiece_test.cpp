// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Tick-Tock → The Timepiece, driven as System Settings
// drives it: placement, clock face, always-shown glyphs and the move
// modifier go through the Timepiece's schema on Apply; the [Animation]
// entry it declares to read is never written from here.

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

class SettingsTimepieceTest : public QObject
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

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid() && m_data.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("config.kcfg"))));
        QVERIFY(QFile::copy(QStringLiteral(STUB_TIMEPIECE_KCFG), m_data.filePath(QStringLiteral("config.kcfg/timepiecesettings.kcfg"))));
        qputenv("XDG_DATA_DIRS", m_data.path().toLocal8Bit());
        m_engine = std::make_shared<QQmlEngine>();
        const KPluginMetaData data(QStringLiteral(TIMEPIECE_KCM));
        QVERIFY2(data.isValid(), TIMEPIECE_KCM);
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {}, m_engine);
        QVERIFY2(result, qPrintable(result.errorString));
        m_module = result.plugin;
        m_module->load();
    }

    void theTraySettingsOnApply()
    {
        QObject *t = nullptr;
        QMetaObject::invokeMethod(m_module, "settings", Q_RETURN_ARG(QObject *, t), Q_ARG(QString, QStringLiteral("timepiecesettings.kcfg")));
        QVERIFY(t);
        QCOMPARE(t->property("Placement").toString(), QStringLiteral("bottom-center"));
        QVERIFY(!t->property("TimepieceSpeed").isValid()); // set in Look and Sound only
        t->setProperty("Placement", QStringLiteral("right-top"));
        t->setProperty("Face", QStringLiteral("wide-digital"));
        t->setProperty("AlwaysShow", QStringList({QStringLiteral("volume"), QStringLiteral("battery")}));
        t->setProperty("MoveModifier", QStringLiteral("alt"));
        QCOMPARE(t->property("Size").toString(), QStringLiteral("theme"));
        t->setProperty("Size", QStringLiteral("large"));
        t->setProperty("IconOrder", QStringList({QStringLiteral("battery"), QStringLiteral("volume")}));
        QVERIFY(m_module->needsSave());
        m_module->save();
        const QByteArray text = rc();
        QVERIFY2(text.contains("[Timepiece]") && text.contains("Placement=right-top") && text.contains("Face=wide-digital")
                     && text.contains("AlwaysShow=volume,battery") && text.contains("MoveModifier=alt") && text.contains("Size=large") && text.contains("IconOrder=battery,volume"),
                 text.constData());
        QVERIFY2(!text.contains("[Animation]"), text.constData());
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
        const QByteArray dir = qgetenv("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (!dir.isEmpty()) {
            QQuickWindow window;
            window.resize(720, 700);
            window.setColor(Qt::white);
            page->setParentItem(window.contentItem());
            page->setSize(QSizeF(window.width(), window.height()));
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(300);
            window.grabWindow().save(QString::fromLocal8Bit(dir) + QStringLiteral("/kcm-timepiece.png"));
            page->setParentItem(nullptr);
        }
    }
};

QTEST_MAIN(SettingsTimepieceTest)
#include "settings_timepiece_test.moc"
