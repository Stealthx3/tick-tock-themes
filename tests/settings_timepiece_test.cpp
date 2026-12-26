// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// System Settings → Workspace → Timepiece, driven as System Settings
// drives it: placement, clock face, always-shown glyphs and the move
// modifier go through the Timepiece's schema on Apply; the [Animation]
// entry it declares to read is never written from here.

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
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

#include "accessible_audit.h"

#include <functional>

namespace
{
QtMessageHandler previousHandler = nullptr;
QStringList layoutWarnings;
void collectLayoutWarnings(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (type == QtWarningMsg && (message.contains(QLatin1String("FormLayout")) || message.contains(QLatin1String("TypeError"))))
        layoutWarnings << message;
    previousHandler(type, context, message);
}

QList<QQuickItem *> itemsWith(QQuickItem *in, const char *property, const QString &value)
{
    QList<QQuickItem *> out;
    std::function<void(QQuickItem *)> walk = [&](QQuickItem *item) {
        if (item->isVisible() && item->property(property).toString() == value)
            out << item;
        for (QQuickItem *child : item->childItems())
            walk(child);
    };
    walk(in);
    return out;
}
} // namespace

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

    // The Tray Apps sub-page (answer 8, 2026-12-25): the apps as the running
    // Timepiece lists them (tick-tock-timepiece docs/dbus.md), staged and
    // written on Apply into [Timepiece][TrayApps][<key>].
    void trayAppsOnApply()
    {
        QObject *tray = m_module->property("trayApps").value<QObject *>();
        QVERIFY(tray);
        QMetaObject::invokeMethod(tray, "useTimepieceAnswer",
                                  Q_ARG(QString, QStringLiteral(R"([{"defaultSource":"hardware","defaultVisibility":"always","icon":"","key":"status:battery","label":"Battery","running":true,"status":true},)"
                                                                R"({"defaultSource":"app-shown","defaultVisibility":"always","icon":"chat-icon","key":"chat","label":"Chat","running":true,"status":false}])")),
                                  Q_ARG(QStringList, QStringList({QStringLiteral("DP-1"), QStringLiteral("eDP-1")})));
        const QVariantList apps = tray->property("apps").toList();
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps.at(1).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Chat"));
        QVERIFY(!m_module->needsSave());
        QMetaObject::invokeMethod(tray, "setVisibility", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(QString, QStringLiteral("never")));
        QMetaObject::invokeMethod(tray, "setFullScreen", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(bool, true));
        QMetaObject::invokeMethod(tray, "setWhen", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(QString, QStringLiteral("screens")));
        QMetaObject::invokeMethod(tray, "setScreenChosen", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(QString, QStringLiteral("eDP-1")), Q_ARG(bool, false));
        QVERIFY(m_module->needsSave());
        QVERIFY2(!rc().contains("TrayApps"), rc().constData()); // not before Apply
        m_module->save();
        QByteArray text = rc();
        QVERIFY2(text.contains("[Timepiece][TrayApps][chat]") && text.contains("Visibility=never") && text.contains("FullScreen=true")
                     && text.contains("Screens=DP-1"),
                 text.constData());

        // When is one choice: a schedule replaces the screens.
        QMetaObject::invokeMethod(tray, "setWhen", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(QString, QStringLiteral("schedule")));
        QMetaObject::invokeMethod(tray, "editRange", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(int, 1),
                                  Q_ARG(QVariantMap, QVariantMap({{QStringLiteral("days"), QVariantList{6, 7}}, {QStringLiteral("from"), QStringLiteral("10:00")}, {QStringLiteral("to"), QStringLiteral("12:00")}})));
        QMetaObject::invokeMethod(tray, "editRange", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(int, 1), Q_ARG(QVariantMap, QVariantMap({{QStringLiteral("to"), QStringLiteral("25:00")}}))); // not a time: ignored
        m_module->save();
        text = rc();
        QVERIFY2(text.contains("Schedule=Mon,Tue,Wed,Thu,Fri 09:00-17:00; Sat,Sun 10:00-12:00") && !text.contains("Screens="), text.constData());
        // A range left with no weekday goes; with none left, the schedule goes.
        QMetaObject::invokeMethod(tray, "editRange", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(int, 0), Q_ARG(QVariantMap, QVariantMap({{QStringLiteral("days"), QVariantList{}}})));
        QMetaObject::invokeMethod(tray, "editRange", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(int, 0), Q_ARG(QVariantMap, QVariantMap({{QStringLiteral("days"), QVariantList{}}})));
        QString when;
        QMetaObject::invokeMethod(tray, "when", Q_RETURN_ARG(QString, when), Q_ARG(QString, QStringLiteral("chat")));
        QCOMPARE(when, QStringLiteral("always"));
        // Back to the app's default: its group goes.
        QMetaObject::invokeMethod(tray, "setVisibility", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(QString, QString()));
        QMetaObject::invokeMethod(tray, "setFullScreen", Q_ARG(QString, QStringLiteral("chat")), Q_ARG(bool, false));
        m_module->save();
        QVERIFY2(!rc().contains("[Timepiece][TrayApps][chat]"), rc().constData());
    }

    void schedulesAreReadAsTheTimepieceWritesThem()
    {
        QObject *tray = m_module->property("trayApps").value<QObject *>();
        QFile f(m_config.filePath(QStringLiteral("ticktockrc")));
        QVERIFY(f.open(QIODevice::Append));
        f.write("\n[Timepiece][TrayApps][gone-app]\nSchedule=Mon-Wed 22:00-06:00; Sat 00:00-00:00\nVisibility=attention\n");
        f.close();
        m_module->load();
        // Known only from the file (no Timepiece answer after load here).
        bool listed = false;
        for (const QVariant &a : tray->property("apps").toList())
            listed = listed || a.toMap().value(QStringLiteral("key")).toString() == QLatin1String("gone-app");
        QVERIFY(listed);
        QVariantList ranges;
        QMetaObject::invokeMethod(tray, "ranges", Q_RETURN_ARG(QVariantList, ranges), Q_ARG(QString, QStringLiteral("gone-app")));
        QCOMPARE(ranges.size(), 2);
        QCOMPARE(ranges.at(0).toMap().value(QStringLiteral("days")).toList(), (QVariantList{1, 2, 3}));
        QCOMPARE(ranges.at(0).toMap().value(QStringLiteral("from")).toString(), QStringLiteral("22:00"));
        QCOMPARE(ranges.at(1).toMap().value(QStringLiteral("days")).toList(), (QVariantList{6}));
        QVERIFY(!m_module->needsSave());
    }

    // Configure… in the Timepiece pie: systemsettings --args tray-apps.
    void opensAtTrayAppsWithItsArgument()
    {
        QVERIFY(!m_module->property("openTrayApps").toBool());
        const KPluginMetaData data(QStringLiteral(TIMEPIECE_KCM));
        auto result = KQuickConfigModuleLoader::loadModule(data, this, {QStringLiteral("tray-apps")}, m_engine);
        QVERIFY2(result, qPrintable(result.errorString));
        QVERIFY(result.plugin->property("openTrayApps").toBool());
        result.plugin->load();
        QQuickItem *main = result.plugin->mainUi();
        QVERIFY2(main, qPrintable(result.plugin->errorString()));
        QTRY_COMPARE(result.plugin->depth(), 2);
        QQuickItem *sub = result.plugin->subPage(0);
        QVERIFY(sub);
        QCOMPARE(QQmlProperty::read(sub, QStringLiteral("Accessible.name"), qmlContext(sub)).toString(), QStringLiteral("Tray Apps"));
        delete result.plugin;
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

    // Last: it puts the page in a window of its own, which the accessibility
    // cache would otherwise outlive for the next test.
    //
    // Icon order (audit TH-26): the arrows have room to draw, and moving a
    // row keeps every row inside the Icon order block with no layout errors
    // (a Repeater straight in the FormLayout broke it on every move).
    void theIconOrderMoves()
    {
        QQuickItem *page = m_module->mainUi();
        QVERIFY(page);
        QQuickWindow window;
        window.resize(900, 1400);
        page->setParentItem(window.contentItem());
        page->setSize(QSizeF(window.width(), window.height()));
        auto restore = qScopeGuard([&] {
            page->setParentItem(nullptr);
        });
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QObject *t = nullptr;
        QMetaObject::invokeMethod(m_module, "settings", Q_RETURN_ARG(QObject *, t), Q_ARG(QString, QStringLiteral("timepiecesettings.kcfg")));
        QVERIFY(t);
        const QStringList before = t->property("IconOrder").toStringList();
        const QString last = QStringLiteral("VPN");

        layoutWarnings.clear();
        previousHandler = qInstallMessageHandler(collectLayoutWarnings);
        auto unhook = qScopeGuard([] {
            qInstallMessageHandler(previousHandler);
        });
        for (int i = 0; i < 4; ++i) {
            QList<QQuickItem *> buttons = itemsWith(page, "text", QStringLiteral("Move %1 earlier").arg(last));
            // The button, not its tooltip's text.
            buttons.removeIf([](QQuickItem *item) {
                return !item->inherits("QQuickToolButton");
            });
            QCOMPARE(buttons.size(), 1);
            QQuickItem *button = buttons.first();
            QVERIFY2(button->property("availableWidth").toReal() >= 16, "no room for the arrow");
            if (!button->isEnabled())
                break;
            QTest::mouseClick(&window, Qt::LeftButton, {}, button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint());
            QTest::qWait(50);
        }
        QVERIFY2(layoutWarnings.isEmpty(), qPrintable(layoutWarnings.join(QLatin1Char('\n'))));
        QVERIFY(t->property("IconOrder").toStringList() != before);

        // Every row label sits above the first "Always show" box.
        const QList<QQuickItem *> always = itemsWith(page, "text", QStringLiteral("Volume"));
        qreal checkBoxY = -1, highest = 0;
        for (QQuickItem *item : always) {
            const qreal y = item->mapToScene(QPointF()).y();
            if (item->inherits("QQuickCheckBox"))
                checkBoxY = y;
        }
        QVERIFY(checkBoxY > 0);
        for (const QString &name : {QStringLiteral("Volume"), QStringLiteral("Battery"), QStringLiteral("VPN"), QStringLiteral("Bluetooth")}) {
            for (QQuickItem *item : itemsWith(page, "text", name)) {
                if (item->inherits("QQuickLabel"))
                    highest = qMax(highest, item->mapToScene(QPointF()).y());
            }
        }
        QVERIFY2(highest < checkBoxY, qPrintable(QStringLiteral("a row at y %1, below Always show at %2").arg(highest).arg(checkBoxY)));
        m_module->load(); // back to the saved settings
    }
};

QTEST_MAIN(SettingsTimepieceTest)
#include "settings_timepiece_test.moc"
