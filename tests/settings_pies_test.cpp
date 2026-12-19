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
#include <QIcon>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

#include <QQmlContext>
#include <QQmlProperty>
#include <functional>

#include "accessible_audit.h"

class SettingsPiesTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config, m_data, m_state;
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
        QVERIFY(m_config.isValid() && m_data.isValid() && m_state.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        // The pie engine's own state (what live pies dim) stays in the run.
        qputenv("XDG_STATE_HOME", m_state.path().toLocal8Bit());
        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("config.kcfg"))));
        for (const auto &[from, to] : {std::pair{STUB_MENUS_KCFG, "contextmenusettings.kcfg"},
                                       std::pair{STUB_PIE_KCFG, "ticktock-pie.kcfg"},
                                       std::pair{STUB_INPUT_KCFG, "ticktock-input.kcfg"},
                                       std::pair{STUB_HOME_KCFG, "homesettings.kcfg"}})
            QVERIFY(QFile::copy(QString::fromUtf8(from), m_data.filePath(QLatin1String("config.kcfg/") + QLatin1String(to))));
        qputenv("XDG_DATA_DIRS", m_data.path().toLocal8Bit());
        // So icon-only buttons show in a snapshot, where Breeze is installed.
        QIcon::setThemeSearchPaths({QStringLiteral("/usr/share/icons")});
        QIcon::setThemeName(QStringLiteral("breeze"));
        // Two pies already have a remembered size, and one other setting.
        QFile seed(rcPath());
        QVERIFY(seed.open(QIODevice::WriteOnly));
        seed.write("[Pie]\nOpeningSpeed=fast\n\n[Pie][Zoom]\nhome=1.5\ntable=0.8\n");
        seed.close();

        QVERIFY(QDir().mkpath(m_data.filePath(QStringLiteral("tick-tock/pies"))));
        QVERIFY(QFile::copy(QStringLiteral(PIE_DESCRIPTOR), m_data.filePath(QStringLiteral("tick-tock/pies/table.json"))));
        m_engine = std::make_shared<QQmlEngine>();
        m_engine->addImportPath(QStringLiteral(QML_IMPORT_DIR));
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

        // Slot memory (F-09): never by default; after N days writes the mode
        // and its number.
        QCOMPARE(menus->property("ForgetSlices").toInt(), 0);
        QCOMPARE(menus->property("ForgetAfterOpenings").toInt(), 20);
        QCOMPARE(menus->property("ForgetAfterDays").toInt(), 30);
        menus->setProperty("ForgetSlices", 2);
        menus->setProperty("ForgetAfterDays", 7);
        m_module->save();
        QVERIFY2(rc().contains("ForgetSlices=afterDays") && rc().contains("ForgetAfterDays=7"), rc().constData());
        // Each number is editable only in its own mode.
        QQuickItem *page = m_module->mainUi();
        QVERIFY(page);
        QQuickItem *days = nullptr, *openings = nullptr;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            if (item->inherits("QQuickSpinBox")) {
                const QString name = QQmlProperty::read(item, QStringLiteral("Accessible.name"), qmlContext(item)).toString();
                if (name.startsWith(QLatin1String("Days")))
                    days = item;
                else if (name.startsWith(QLatin1String("Openings")))
                    openings = item;
            }
            for (QQuickItem *child : item->childItems())
                find(child);
        };
        find(page);
        QVERIFY(days && openings);
        QVERIFY(days->isEnabled() && !openings->isEnabled());
        menus->setProperty("ForgetSlices", 0);
        QVERIFY(!days->isEnabled() && !openings->isEnabled());
        m_module->load();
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

    void zoomInputs()
    {
        QObject *input = settings(QStringLiteral("ticktock-input.kcfg"));
        QVERIFY(input);
        QCOMPARE(input->property("ZoomPinch").toBool(), true);
        input->setProperty("ZoomPinch", false);
        m_module->save();
        QVERIFY2(rc().contains("[Input]") && rc().contains("ZoomPinch=false"), rc().constData());
    }

    void typingInAPie()
    {
        QObject *home = settings(QStringLiteral("homesettings.kcfg"));
        QVERIFY(home);
        QCOMPARE(home->property("TypeToSearch").toBool(), true);
        home->setProperty("TypeToSearch", false);
        m_module->save();
        QVERIFY2(rc().contains("[Home]") && rc().contains("TypeToSearch=false"), rc().constData());
    }

    void editAStaticPie()
    {
        QObject *editor = m_module->property("editor").value<QObject *>();
        QVERIFY(editor);
        QCOMPARE(editor->property("current").toString(), QStringLiteral("table"));
        QCOMPARE(editor->property("slices").toList().size(), 3);
        QVERIFY(!m_module->needsSave());
        QMetaObject::invokeMethod(editor, "move", Q_ARG(int, 0), Q_ARG(int, 1));
        QMetaObject::invokeMethod(editor, "replace", Q_ARG(int, 0), Q_ARG(QString, QStringLiteral("item:screens"))); // fixed stays
        QVERIFY(!editor->property("error").toString().isEmpty());
        QMetaObject::invokeMethod(editor, "remove", Q_ARG(int, 2));
        QMetaObject::invokeMethod(editor, "add", Q_ARG(int, 2), Q_ARG(QString, QStringLiteral("item:screens")));
        QVERIFY(m_module->needsSave());
        QVERIFY(!rc().contains("[Layouts]")); // not before Apply
        m_module->save();
        QVERIFY2(rc().contains("[Layouts]") && rc().contains("table=item:settings,item:widgets,item:screens"), rc().constData());
        QVERIFY(editor->property("menu").toString().contains(QLatin1String("\"label\":\"Screens\"")));
        QMetaObject::invokeMethod(editor, "remove", Q_ARG(int, 2));
        QVERIFY(editor->property("menu").toString().contains(QLatin1String("{\"gap\":true}")));
        QMetaObject::invokeMethod(editor, "restoreDefault");
        m_module->save();
        QVERIFY2(!rc().contains("table="), rc().constData()); // the default is not written
    }

    // A pie keeps at least one slice (audit TH-32): removing them all left
    // an empty ring. The last remove is refused with a message.
    void aPieKeepsOneSlice()
    {
        QObject *editor = m_module->property("editor").value<QObject *>();
        QVERIFY(editor);
        auto filled = [editor] {
            int n = 0;
            for (const QVariant &v : editor->property("slices").toList())
                n += v.toMap().value(QStringLiteral("empty")).toBool() ? 0 : 1;
            return n;
        };
        for (int guard = 0; guard < 16 && filled() > 1; ++guard) {
            const QVariantList all = editor->property("slices").toList();
            for (int i = 0; i < all.size(); ++i) {
                const QVariantMap s = all.at(i).toMap();
                if (!s.value(QStringLiteral("empty")).toBool() && !s.value(QStringLiteral("fixed")).toBool()) {
                    QMetaObject::invokeMethod(editor, "remove", Q_ARG(int, i));
                    break;
                }
            }
        }
        if (filled() > 1)
            QSKIP("every remaining slice is fixed");
        QCOMPARE(filled(), 1);
        const QVariantList all = editor->property("slices").toList();
        for (int i = 0; i < all.size(); ++i) {
            if (!all.at(i).toMap().value(QStringLiteral("empty")).toBool())
                QMetaObject::invokeMethod(editor, "remove", Q_ARG(int, i));
        }
        QCOMPARE(filled(), 1);
        QVERIFY(!editor->property("error").toString().isEmpty());
        QMetaObject::invokeMethod(editor, "restoreDefault");
        m_module->load();
    }

    // Full pie, fan and half-fan each have a layout; a form without its own
    // follows the one before, and each resets by itself.
    void everyFormHasItsLayout()
    {
        QObject *editor = m_module->property("editor").value<QObject *>();
        QVERIFY(editor);
        auto entries = [&] {
            QStringList out;
            const QVariantList slices = editor->property("slices").toList();
            for (const QVariant &s : slices)
                out << s.toMap().value(QStringLiteral("entry")).toString();
            return out.join(QLatin1Char(','));
        };
        const QString full = entries();
        QMetaObject::invokeMethod(editor, "move", Q_ARG(int, 0), Q_ARG(int, 2));
        const QString moved = entries();
        QVERIFY(moved != full);
        editor->setProperty("form", 1);
        QCOMPARE(entries(), moved); // the fan follows the full pie
        QCOMPARE(editor->property("fan").toMap().value(QStringLiteral("start")).toInt(), 270);
        QMetaObject::invokeMethod(editor, "move", Q_ARG(int, 0), Q_ARG(int, 1));
        const QString fan = entries();
        editor->setProperty("form", 2);
        QCOMPARE(entries(), fan); // the half-fan follows the fan
        QVERIFY(editor->property("fan").toMap().value(QStringLiteral("corner")).toBool());
        m_module->save();
        QVERIFY2(rc().contains("table=") && rc().contains("table@fan=") && !rc().contains("table@corner="), rc().constData());
        m_module->load();
        editor->setProperty("form", 1);
        QCOMPARE(entries(), fan);
        QMetaObject::invokeMethod(editor, "restoreDefault");
        QCOMPARE(entries(), moved);
        editor->setProperty("form", 0);
        QCOMPARE(entries(), moved); // the full pie's own reset is separate
        QMetaObject::invokeMethod(editor, "restoreDefault");
        m_module->save();
        QVERIFY2(!rc().contains("table@fan=") && !rc().contains("table="), rc().constData());
    }

    // The person's icon: one per item, for every form, and resettable.
    void aSliceCanHaveItsOwnIcon()
    {
        QObject *editor = m_module->property("editor").value<QObject *>();
        QVERIFY(editor);
        editor->setProperty("form", 0);
        auto slice = [&] {
            return editor->property("slices").toList().at(0).toMap();
        };
        const QString own = slice().value(QStringLiteral("icon")).toString();
        QMetaObject::invokeMethod(editor, "setIcon", Q_ARG(int, 0), Q_ARG(QString, QStringLiteral("games")));
        QCOMPARE(slice().value(QStringLiteral("icon")).toString(), QStringLiteral("games"));
        QVERIFY(editor->property("menu").toString().contains(QLatin1String("\"icon\":\"games\"")));
        editor->setProperty("form", 2);
        QCOMPARE(slice().value(QStringLiteral("icon")).toString(), QStringLiteral("games"));
        QVERIFY(m_module->needsSave());
        m_module->save();
        QVERIFY2(rc().contains("[Icons][table]") && rc().contains("widgets=games"), rc().constData());
        m_module->load();
        QCOMPARE(slice().value(QStringLiteral("icon")).toString(), QStringLiteral("games"));
        QMetaObject::invokeMethod(editor, "setIcon", Q_ARG(int, 0), Q_ARG(QString, QString()));
        QCOMPARE(slice().value(QStringLiteral("icon")).toString(), own);
        m_module->save();
        QVERIFY2(!rc().contains("widgets=games"), rc().constData());
        editor->setProperty("form", 0);
    }

    // The preview dims what the live pie dimmed when it was last shown
    // (audit LW-40): a live Table pie with Wallpaper disabled, shown as its
    // owner shows it, leaves the engine's record; the preview reads it, maps
    // its slots to the live ids and dims Wallpaper's. Its own pie records
    // nothing, so the live record survives the preview.
    void thePreviewDimsWhatTheLivePieDims()
    {
        QQmlComponent live(m_engine.get());
        live.setData("import QtQuick\nimport org.ticktock.pieengine\n"
                     "PieController { screen: Qt.rect(0, 0, 800, 600)\n"
                     "  function show(json) { return summonJson(json, 400, 300, PieController.NodeChain, false, false) } }",
                     QUrl(QStringLiteral("file:///live-table.qml")));
        QScopedPointer<QObject> pie(live.create());
        QVERIFY2(pie, qPrintable(live.errorString()));
        if (pie->metaObject()->indexOfProperty("recordDims") < 0)
            QSKIP("The pie engine predates dimmedSlices (tick-tock-pie-engine#111)");
        const auto dims = [](QObject *controller) {
            QVariantMap out;
            QMetaObject::invokeMethod(controller, "dimmedSlices", Q_RETURN_ARG(QVariantMap, out), Q_ARG(QString, QStringLiteral("table")),
                                      Q_ARG(QStringList, QStringList()));
            return out;
        };
        QVERIFY(dims(pie.data()).isEmpty()); // never shown
        QVariant ok;
        QMetaObject::invokeMethod(pie.data(), "show", Q_RETURN_ARG(QVariant, ok),
                                  Q_ARG(QVariant, QStringLiteral(R"({"format":"org.ticktock.menu","version":2,"menu":{"id":"table","label":"Table","items":[)"
                                                                 R"({"id":"widgets","label":"Widgets","action":{"type":"t"}},)"
                                                                 R"({"id":"settings","label":"Settings","action":{"type":"t"}},)"
                                                                 R"({"id":"wallpaper","label":"Wallpaper","enabled":false,"description":"Locked","action":{"type":"t"}}]}})")));
        QVERIFY2(ok.toBool(), qPrintable(pie->property("lastError").toString()));
        QTRY_VERIFY(dims(pie.data()).contains(QStringLiteral("wallpaper")));
        QMetaObject::invokeMethod(pie.data(), "dismiss");

        QObject *editor = m_module->property("editor").value<QObject *>();
        QVERIFY(editor);
        editor->setProperty("current", QStringLiteral("table"));
        const QStringList liveIds = editor->property("liveIds").toStringList();
        const int wallpaper = liveIds.indexOf(QStringLiteral("wallpaper"));
        QVERIFY2(wallpaper >= 0, qPrintable(liveIds.join(u',')));
        QVERIFY(liveIds.contains(QStringLiteral("widgets")));

        QQuickItem *page = m_module->mainUi();
        QVERIFY(page);
        QQuickItem *preview = nullptr;
        std::function<void(QQuickItem *)> find = [&](QQuickItem *item) {
            if (!preview && item->property("liveIds").isValid() && item->property("controller").isValid())
                preview = item;
            for (QQuickItem *child : item->childItems())
                find(child);
        };
        QTRY_VERIFY((find(page), preview != nullptr));
        QObject *controller = preview->property("controller").value<QObject *>();
        QVERIFY(controller);
        QCOMPARE(controller->property("recordDims").toBool(), false);
        // Sized here: with no window, the page's layout never runs.
        preview->setSize(QSizeF(400, 400));
        QMetaObject::invokeMethod(preview, "show");
        const auto slice = [&](int i) {
            const QVariantList slices = controller->property("levels").toList().value(0).toMap().value(QStringLiteral("slices")).toList();
            for (const QVariant &v : slices) {
                if (v.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("slot-%1").arg(i))
                    return v.toMap();
            }
            return QVariantMap();
        };
        QTRY_VERIFY(!slice(wallpaper).isEmpty());
        QCOMPARE(slice(wallpaper).value(QStringLiteral("enabled")).toBool(), false);
        for (int i = 0; i < liveIds.size(); ++i) {
            if (i != wallpaper && !liveIds.at(i).isEmpty())
                QVERIFY2(slice(i).value(QStringLiteral("enabled")).toBool(), qPrintable(liveIds.at(i)));
        }
        // The preview's own pie, which dims Wallpaper too, replaced nothing:
        // the reason is still the live pie's.
        QTest::qWait(50);
        QCOMPARE(dims(controller).value(QStringLiteral("wallpaper")).toString(), QStringLiteral("Locked"));

        // The preview is one picture: the slice list reads what it dims.
        const auto described = [&](int i) {
            QQuickItem *row = nullptr;
            std::function<void(QQuickItem *)> findRow = [&](QQuickItem *item) {
                if (!row && item->objectName() == QStringLiteral("sliceRow-%1").arg(i))
                    row = item;
                for (QQuickItem *child : item->childItems())
                    findRow(child);
            };
            findRow(page);
            return row ? QQmlProperty(row, QStringLiteral("Accessible.description"), qmlContext(row)).read().toString() : QStringLiteral("(no row)");
        };
        QTRY_COMPARE(described(wallpaper), QStringLiteral("Dimmed in the live pie: Locked"));
        QCOMPARE(described(liveIds.indexOf(QStringLiteral("widgets"))), QString());

        // The list draws Ember's glyphs in the text color: their files are
        // black, and were next to invisible on a dark page.
        int glyphs = 0;
        std::function<void(QQuickItem *)> checkIcons = [&](QQuickItem *item) {
            if (item->objectName() == QLatin1String("sliceIcon") && item->property("source").toString().startsWith(QLatin1String("tt-"))) {
                ++glyphs;
                QVERIFY2(item->property("isMask").toBool(), qPrintable(item->property("source").toString()));
            }
            for (QQuickItem *child : item->childItems())
                checkIcons(child);
        };
        checkIcons(page);
        QVERIFY(glyphs > 0);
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
        // The preview is one named picture: its look is inert, and none of
        // its slices is offered as a menu item (audit TH-27).
        QQuickItem *look = nullptr;
        std::function<void(QQuickItem *)> findLook = [&](QQuickItem *item) {
            if (!look && item->property("inert").isValid() && item->property("colors").isValid())
                look = item;
            for (QQuickItem *child : item->childItems())
                findLook(child);
        };
        QTRY_VERIFY((findLook(page), look != nullptr));
        QVERIFY(look->property("inert").toBool());
        int menuItems = 0;
        std::function<void(QQuickItem *)> offered = [&](QQuickItem *item) {
            const int role = QQmlProperty::read(item, QStringLiteral("Accessible.role"), qmlContext(item)).toInt();
            if (role == QAccessible::MenuItem) {
                ++menuItems;
                QVERIFY2(QQmlProperty::read(item, QStringLiteral("Accessible.ignored"), qmlContext(item)).toBool(),
                         qPrintable(QQmlProperty::read(item, QStringLiteral("Accessible.name"), qmlContext(item)).toString()));
            }
            for (QQuickItem *child : item->childItems())
                offered(child);
        };
        offered(look);
        const QByteArray dir = qgetenv("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (!dir.isEmpty()) {
            QQuickWindow window;
            window.resize(760, 1100);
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
