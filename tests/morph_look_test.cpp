// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The morph from a pie to a control in the real look (ThemedLook.qml), driven
// as tick-tock-controls' ControlHost drives it: the pie gathers, holds and
// gives way, Back plays it the other way, and every way out leaves the pie
// whole. Run twice: with the ring (Qt's null graphics backend), and on the
// software renderer, where all of it is a cross-fade.

#include "rebuildwatch.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTest>
#include <QThread>

#include <algorithm>
#include <memory>

static int s_loops = 0;
static QtMessageHandler s_next = nullptr;
static void countLoops(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    s_loops += message.contains(QLatin1String("Binding loop detected")) ? 1 : 0;
    if (s_next) {
        s_next(type, context, message);
    }
}

using namespace Qt::StringLiterals;

class MorphLookTest : public QObject
{
    Q_OBJECT

    QQmlEngine m_engine;
    std::unique_ptr<QQuickWindow> m_window;
    QObject *m_pie = nullptr;
    QQuickItem *m_look = nullptr;

    static QQuickItem *find(QQuickItem *root, const QString &name)
    {
        if (root->objectName() == name) {
            return root;
        }
        for (QQuickItem *child : root->childItems()) {
            if (QQuickItem *found = find(child, name)) {
                return found;
            }
        }
        return nullptr;
    }
    QQuickItem *item(const char *name) const
    {
        return find(m_look, QString::fromLatin1(name));
    }
    void load(const char *theme = "", double speed = 1)
    {
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent c(&m_engine);
        c.setData(R"(
            import QtQuick
            import org.ticktock.pieengine
            import org.ticktock.themes
            Window {
                id: win
                width: 700; height: 700; visible: true
                property string source: ""
                property real speed: 1
                property alias pie: pie
                property alias view: view
                function summon(fan) {
                    const leaf = (id, icon) => ({ id: id, label: id, icon: icon, action: { type: "none" } });
                    const menu = JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: { id: "p", label: "Pie", items: [
                        { id: "wifi", label: "Wi-Fi", icon: "tt-wifi", checked: true, control: { type: "flip", binding: "wifi" } },
                        { id: "volume", label: "Volume", icon: "tt-volume", description: "56%", control: { type: "dial", binding: "v" } },
                        leaf("sun", "tt-sun"), leaf("mic", "tt-mic"),
                        { id: "more", label: "More", icon: "tt-apps", items: [leaf("a", "tt-apps"), leaf("b", "tt-apps"), leaf("c", "tt-apps")] },
                        { id: "music", label: "Music", icon: "tt-music", action: { type: "none", stays: true } }] } });
                    return fan ? pie.summonFanJson(menu, 350, 690, PieController.EdgeFan, 270, true, 30, PieController.NodeChain, true, false, "", 40, true)
                               : pie.summonJson(menu, 350, 350, PieController.NodeChain, false, false);
                }
                PieController { id: pie; rememberZoom: false; controlsAvailable: true; controlMorph: true; screen: Qt.rect(0, 0, 700, 700) }
                Theme { id: other; source: win.source }
                Component { id: look; ThemedLook { theme: win.source ? other : null } }
                PieView { id: view; anchors.fill: parent; controller: pie; look: look; motionScale: win.speed; soundMuted: true }
            })", QUrl(u"qrc:/morphlook"_s));
        m_window.reset(qobject_cast<QQuickWindow *>(c.createWithInitialProperties({{u"source"_s, QString::fromLocal8Bit(theme)}, {u"speed"_s, speed}})));
        QVERIFY2(m_window, qPrintable(c.errorString()));
        // A display's pace (see morph_ring_test.cpp).
        connect(m_window.get(), &QQuickWindow::afterRendering, this, [] { QThread::msleep(8); }, Qt::DirectConnection);
        m_pie = m_window->property("pie").value<QObject *>();
        m_look = m_window->property("view").value<QQuickItem *>()->property("lookItem").value<QQuickItem *>();
        QVERIFY(m_pie && m_look);
    }
    void summon(bool fan = false)
    {
        QVariant ok;
        QVERIFY(QMetaObject::invokeMethod(m_window.get(), "summon", Q_RETURN_ARG(QVariant, ok), Q_ARG(QVariant, fan)));
        QVERIFY(ok.toBool());
        QTest::qWait(m_window->property("speed").toDouble() > 0 ? 500 : 60);
        for (int i = 0; i < 2; ++i) {
            QMetaObject::invokeMethod(m_pie, "step", Q_ARG(int, 1)); // onto Volume
        }
        QTest::qWait(50);
    }
    void call(const char *method)
    {
        QVERIFY(QMetaObject::invokeMethod(m_pie, method));
    }
    void choose(int index = 1)
    {
        QVERIFY(QMetaObject::invokeMethod(m_pie, "chooseItem", Q_ARG(int, index)));
    }
    bool morphing() const
    {
        return m_look->property("morphing").toBool();
    }
    bool ring() const
    {
        return item("morphRing")->isVisible();
    }
    /// The ring can be drawn here: shaders compiled in, and not the software renderer.
    bool usable() const
    {
        return item("morphRing")->property("usable").toBool();
    }
    /// The pie as if nothing had happened: there, whole, its icons in their places.
    void isWhole()
    {
        QVERIFY(!morphing());
        QVERIFY(!ring());
        QQuickItem *level = item("level-0");
        QVERIFY(level && level->isVisible());
        QTRY_COMPARE_WITH_TIMEOUT(level->opacity(), 1.0, 1000);
        for (int i = 0; i < 6; ++i) {
            QQuickItem *slice = find(level, u"slice-0-%1"_s.arg(i));
            QVERIFY(slice);
            QQuickItem *mark = find(slice, u"mark"_s);
            QVERIFY(mark && mark->isVisible());
            QQuickItem *shrink = mark->parentItem();
            QCOMPARE(shrink->opacity(), 1.0);
            QCOMPARE(shrink->scale(), 1.0);
            QCOMPARE(shrink->parentItem()->position(), QPointF(0, 0));
        }
        QVERIFY(item("hub")->isVisible());
        QCOMPARE(item("hubName")->property("text").toString(), u"Volume"_s);
    }

private Q_SLOTS:
    void init()
    {
        s_loops = 0;
        s_next = qInstallMessageHandler(countLoops);
    }
    void cleanup()
    {
        m_window.reset();
        qInstallMessageHandler(s_next);
        QCOMPARE(s_loops, 0); // in any of them
    }

    void itGathersHoldsAndGivesWay()
    {
        load();
        if (!usable()) {
            QSKIP("no ring here: see itCrossFades");
        }
        summon();
        QQuickItem *slice = item("slice-0-1");
        choose();
        QVERIFY(morphing());
        QVERIFY(ring());
        QVERIFY(item("level-0")->isVisible()); // its icons slide over the ring
        QCOMPARE(item("slice-0-1"), slice); // the same ones, not made again
        QVERIFY(item("hub")->isVisible());
        QCOMPARE(item("hubName")->property("text").toString(), u"Volume"_s);
        // It holds for as long as it takes.
        QTest::qWait(700);
        QVERIFY(ring());
        call("controlReady");
        QCOMPARE(item("morphRing")->property("amber").toDouble(), 0.0); // the control's piece has it
        QTRY_VERIFY_WITH_TIMEOUT(!ring(), 2000);
        QVERIFY(!morphing());
        QVERIFY(!item("level-0")->isVisible());
        QVERIFY(!item("hub")->isVisible());
        // And back, into the same slices.
        call("settleControl");
        call("back");
        QVERIFY(ring());
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 2000);
        QCOMPARE(item("slice-0-1"), slice);
        isWhole();
    }

    void theSlicesAreThereAsTheRingGoes()
    {
        // A Shape that was invisible is built as it shows, one frame late: the
        // pie blinked as Back ended. Under the ring its slices are see-through.
        load();
        if (!usable()) {
            QSKIP("no ring here");
        }
        summon();
        RebuildWatch watch(m_window.get());
        choose();
        call("controlReady");
        call("settleControl");
        call("back");
        QVERIFY(ring());
        QTest::qWait(150); // what the way back itself puts together
        watch.start();
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 2000);
        QTest::qWait(100);
        const QList<int> frames = watch.frames();
        QVERIFY(frames.size() > 5);
        // The badges, the hub's line and the aim hand come then; not eight slices.
        QVERIFY2(*std::max_element(frames.begin(), frames.end()) < 10, qPrintable(QString::number(*std::max_element(frames.begin(), frames.end()))));
        isWhole();
    }

    void theTickRingGoesRoundAnyControlThatAsks()
    {
        // A reel opened from within a control (the music control's players).
        load();
        summon();
        choose();
        call("settleControl");
        QVERIFY(!item("reelRing")->isVisible());
        m_look->setProperty("controlRingShown", true);
        QVERIFY(item("reelRing")->isVisible());
        m_look->setProperty("controlRingShown", false);
        QVERIFY(!item("reelRing")->isVisible());
        m_look->setProperty("controlRingShown", true);
        call("back");
        QVERIFY(!item("reelRing")->isVisible()); // never round a pie
    }

    void nothingIsBuiltWhileItMoves()
    {
        load();
        if (!usable()) {
            QSKIP("no ring here");
        }
        summon();
        RebuildWatch watch(m_window.get());
        QTest::qWait(300);
        watch.start();
        choose();
        QTest::qWait(600);
        // The first frames may: the ring, the hub's icon and its second line.
        const QList<int> frames = watch.frames();
        QVERIFY2(frames.size() > 10, qPrintable(QString::number(frames.size())));
        const int late = int(std::count_if(frames.begin() + 4, frames.end(), [](int n) { return n > 0; }));
        QVERIFY2(late == 0, qPrintable(u"something was built in %1 of %2 later frames"_s.arg(late).arg(frames.size() - 4)));
    }

    void inputEndsItAtOnce()
    {
        load();
        summon();
        choose();
        QTest::qWait(60);
        call("settleControl");
        QVERIFY(!morphing());
        QVERIFY(!ring());
        QVERIFY(!item("level-0")->isVisible());
        QVERIFY(!item("hub")->isVisible());
        call("back");
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 2000);
        isWhole();
    }

    void leavingEarlyLeavesThePieWhole_data()
    {
        QTest::addColumn<int>("after");
        QTest::addColumn<bool>("ready");
        QTest::newRow("at once") << 0 << false;
        QTest::newRow("in the gather") << 80 << false;
        QTest::newRow("in the hold") << 400 << false;
        QTest::newRow("as the control comes") << 60 << true;
    }
    void leavingEarlyLeavesThePieWhole()
    {
        QFETCH(int, after);
        QFETCH(bool, ready);
        load();
        summon();
        choose();
        if (ready) {
            QTest::qWait(140);
            call("controlReady");
        }
        QTest::qWait(after);
        call("back");
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 2000);
        isWhole();
    }

    void aDismissalOrAnotherPieEndsIt()
    {
        load();
        summon();
        choose();
        QTest::qWait(60);
        call("dismiss");
        QVERIFY(!morphing());
        QVERIFY(!ring());
        summon();
        isWhole();
        choose();
        QTest::qWait(60);
        summon(); // over it
        QVERIFY(!morphing());
        isWhole();
    }

    void aFanFromTheClock()
    {
        load();
        summon(true);
        choose();
        QCOMPARE(ring(), usable());
        QTest::qWait(250);
        call("controlReady");
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 2000);
        call("settleControl");
        call("back");
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 2000);
        QTRY_VERIFY_WITH_TIMEOUT(item("hublessPlate")->parentItem()->opacity() == 1.0, 2000);
        QVERIFY(item("hublessPlate")->isVisible());
    }

    /// Reduced motion, petals, no shaders: the pie waits as it is, then a
    /// short cross-fade. Never nothing on the screen.
    void itCrossFades_data()
    {
        QTest::addColumn<QString>("theme");
        QTest::addColumn<double>("speed");
        QTest::newRow("effects off") << QString() << 0.0;
        QTest::newRow("petals") << QStringLiteral(PETAL_DIR) << 1.0;
        QTest::newRow("as this renderer can") << QString() << 1.0;
    }
    void itCrossFades()
    {
        QFETCH(QString, theme);
        QFETCH(double, speed);
        load(theme.toLocal8Bit().constData(), speed);
        if (speed > 0 && theme.isEmpty() && usable()) {
            QSKIP("the ring is drawn here");
        }
        summon();
        choose();
        QVERIFY(morphing());
        QVERIFY(!ring());
        QTest::qWait(300);
        QVERIFY(item("level-0")->isVisible());
        QCOMPARE(item("level-0")->opacity(), 1.0);
        QCOMPARE(item("hub")->opacity(), 1.0);
        call("controlReady");
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 1000);
        QVERIFY(!item("level-0")->isVisible());
        call("settleControl");
        call("back");
        QTRY_VERIFY_WITH_TIMEOUT(!morphing(), 1000);
        isWhole();
    }

    /// With a host that has no morph, a control takes the pie's place as before.
    void withoutAMorphNothingWaits()
    {
        load();
        m_pie->setProperty("controlMorph", false);
        summon();
        choose();
        QVERIFY(!morphing());
        QTRY_VERIFY_WITH_TIMEOUT(!item("level-0")->isVisible(), 1000);
        call("back");
        QVERIFY(!morphing());
        QTest::qWait(700);
        isWhole();
    }

    /// Back from a submenu leaves the level it left folding away. With effects
    /// off that fold is over as it starts, inside the list it is made from: a
    /// binding loop, 30 times in one of the Timepiece's tests (2026-12-16).
    void foldingMakesNoBindingLoop_data()
    {
        QTest::addColumn<double>("speed");
        QTest::newRow("effects on") << 1.0;
        QTest::newRow("effects off") << 0.0;
    }
    void foldingMakesNoBindingLoop()
    {
        QFETCH(double, speed);
        load("", speed);
        s_loops = 0;
        for (int i = 0; i < 3; ++i) {
            summon();
            choose(4);
            QTest::qWait(60);
            call("back");
            QTest::qWait(20);
            choose(4); // again, while the last one may still fold
            QTest::qWait(60);
            call("back");
            QTRY_VERIFY_WITH_TIMEOUT(!item("folding-1"), 3000); // and it is gone in the end
            call("dismiss");
            QTest::qWait(speed > 0 ? 400 : 60);
        }
        QCOMPARE(s_loops, 0);
    }

    /// An action that stays (tick-tock-pie-engine#127) leaves the pie open:
    /// what the look prepared for its close is undone, and an error is said.
    void anActionThatStays()
    {
        load();
        summon();
        choose(5);
        QTRY_COMPARE_WITH_TIMEOUT(m_look->property("_selected").toBool(), false, 1000);
        QVERIFY(m_pie->property("open").toBool());
        QVERIFY(item("level-0")->isVisible());
        QSignalSpy said(m_look, SIGNAL(announced(QString)));
        QVERIFY(QMetaObject::invokeMethod(m_pie, "done", Q_ARG(QString, u"Elisa did not start"_s)));
        QCOMPARE(said.count(), 1);
        QVERIFY2(said.constFirst().constFirst().toString().contains(u"Elisa did not start"_s), qPrintable(said.constFirst().constFirst().toString()));
        // Esc then closes without the chosen slice's flash before it.
        QElapsedTimer clock;
        clock.start();
        call("dismiss");
        QTRY_VERIFY_WITH_TIMEOUT(!m_look->property("closing").toBool(), 2000);
        QVERIFY2(clock.elapsed() < 400, qPrintable(QString::number(clock.elapsed())));
    }

    /// Opening a submenu and going back are as they were: every level is made
    /// anew and blooms.
    void submenusAreUntouched()
    {
        load();
        summon();
        choose(4);
        QTest::qWait(500);
        QVERIFY(!morphing());
        QVERIFY(item("slice-1-0"));
        call("back");
        QTest::qWait(600);
        QVERIFY(item("slice-0-4"));
        QVERIFY(item("level-0")->isVisible());
    }
};

QTEST_MAIN(MorphLookTest)
#include "morph_look_test.moc"
