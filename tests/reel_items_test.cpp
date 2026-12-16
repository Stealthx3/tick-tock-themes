// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The look makes nothing for the items of a reel: tick-tock-controls draws it.
// It used to make a whole slice for each, hidden, and the Apps reel's 233 took
// half a second as it opened (2026-12-16). Counted, not timed: a reel of 240
// must add exactly as many items to the scene as one of 12.

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class ReelItemsTest : public QObject
{
    Q_OBJECT

    static int count(const QQuickItem *item)
    {
        int n = 1;
        for (const QQuickItem *child : item->childItems()) {
            n += count(child);
        }
        return n;
    }

private Q_SLOTS:
    void aReelAddsNothingPerItem()
    {
        QQmlEngine engine;
        engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent c(&engine);
        c.setData(R"(
            import QtQuick
            import org.ticktock.pieengine
            import org.ticktock.themes
            Window {
                id: win
                width: 900; height: 700; visible: true
                property alias pie: pie
                property alias view: view
                function summon(apps) {
                    const leaf = i => ({ id: "a" + i, label: "Application " + i, icon: "tt-apps", action: { type: "none" } });
                    const menu = { id: "p", label: "Pie", items: [{ id: "all", label: "All apps", icon: "tt-apps", items: [...Array(apps).keys()].map(leaf) },
                                                                  leaf("x"), leaf("y"), leaf("z")] };
                    return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: menu }), 450, 350, PieController.NodeChain, false, false);
                }
                PieController { id: pie; rememberZoom: false; controlsAvailable: true; screen: Qt.rect(0, 0, 900, 700) }
                Component { id: look; ThemedLook {} }
                PieView { id: view; anchors.fill: parent; controller: pie; look: look; motionScale: 0; soundMuted: true }
            })", QUrl(u"qrc:/reelitems"_s));
        const std::unique_ptr<QQuickWindow> window(qobject_cast<QQuickWindow *>(c.create()));
        QVERIFY2(window, qPrintable(c.errorString()));
        auto *pie = window->property("pie").value<QObject *>();
        auto *view = window->property("view").value<QQuickItem *>();

        const auto opened = [&](int apps, int *pieItems, int *back) {
            QVariant ok;
            QMetaObject::invokeMethod(window.get(), "summon", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, apps));
            QTest::qWait(50);
            *pieItems = count(view);
            QMetaObject::invokeMethod(pie, "chooseItem", Q_ARG(int, 0));
            QTest::qWait(50);
            const int items = pie->property("controlActive").toBool() ? count(view) : -1;
            QMetaObject::invokeMethod(pie, "back");
            QTest::qWait(50);
            *back = count(view);
            QMetaObject::invokeMethod(pie, "dismiss");
            QTest::qWait(50);
            return items;
        };
        int pieFew = 0, pieMany = 0, backFew = 0, backMany = 0;
        const int few = opened(12, &pieFew, &backFew);
        const int many = opened(240, &pieMany, &backMany);
        qInfo("items in the look: the pie %d, a reel of 12 over it %d, a reel of 240 over it %d, back %d", pieMany, few, many, backMany);
        QVERIFY2(few > 0 && many > 0, "a reel did not open");
        QCOMPARE(many, few);
        // Back shows the pie again, whole.
        QCOMPARE(backMany, pieMany);
        QCOMPARE(backFew, pieFew);
    }
};

QTEST_MAIN(ReelItemsTest)
#include "reel_items_test.moc"
