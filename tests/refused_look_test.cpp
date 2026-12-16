// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A dimmed slice that is chosen (the maintainer, 2026-12-16: "Say why"): its
// rim flashes once, in the label's colour and at full strength, the hub names
// it and says why, and a screen reader hears that once. Nothing is made for it
// before it happens.

#include <QColor>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
/// A drawn item by name: what a Repeater made is no child in findChild()'s sense.
QQuickItem *drawnIn(QQuickItem *from, const QString &name)
{
    for (QQuickItem *c : from->childItems()) {
        if (c->objectName() == name) {
            return c;
        }
        if (QQuickItem *found = drawnIn(c, name)) {
            return found;
        }
    }
    return nullptr;
}

/// What an item's opacity comes to on the screen.
qreal strength(const QQuickItem *item)
{
    qreal o = 1;
    for (; item; item = item->parentItem()) {
        o *= item->opacity();
    }
    return o;
}
}

class RefusedLookTest : public QObject
{
    Q_OBJECT

    QQmlEngine m_engine;
    std::unique_ptr<QQuickWindow> m_window;
    QObject *m_pie = nullptr;
    QQuickItem *m_view = nullptr;

    void choose(int slice)
    {
        QMetaObject::invokeMethod(m_pie, "chooseItem", Q_ARG(int, slice));
    }
    QQuickItem *sign() const
    {
        return drawnIn(m_view, u"refusal-0-1"_s);
    }

private Q_SLOTS:
    void init()
    {
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent c(&m_engine);
        c.setData(R"(
            import QtQuick
            import org.ticktock.pieengine
            import org.ticktock.themes
            Window {
                width: 700; height: 600; visible: true; color: "#26303a"
                property alias pie: pie
                property alias view: view
                property var heard: []
                function summon() {
                    const leaf = (id, name, more) => Object.assign({ id: id, label: name, action: { type: "none" } }, more ?? {});
                    const menu = { id: "p", label: "Pie", items: [leaf("a", "Apps"), leaf("m", "Music", { enabled: false, description: "Nothing is playing" }),
                                                                  leaf("b", "Windows"), leaf("c", "Table"), leaf("d", "Power"), leaf("e", "Settings")] };
                    return pie.summonJson(JSON.stringify({ format: "org.ticktock.menu", version: 2, menu: menu }), 350, 300, PieController.NodeChain, false, false);
                }
                PieController { id: pie; rememberZoom: false; screen: Qt.rect(0, 0, 700, 600) }
                Component { id: look; ThemedLook { onAnnounced: (text) => heard = heard.concat([text]) } }
                PieView { id: view; anchors.fill: parent; controller: pie; look: look; soundMuted: true }
            })",
                  QUrl(u"qrc:/refusedlook"_s));
        m_window.reset(qobject_cast<QQuickWindow *>(c.create()));
        QVERIFY2(m_window, qPrintable(c.errorString()));
        m_pie = m_window->property("pie").value<QObject *>();
        m_view = m_window->property("view").value<QQuickItem *>();
        if (m_pie->metaObject()->indexOfSignal("sliceRefused(int)") < 0) {
            QSKIP("this engine does not tell of a dimmed slice that was chosen");
        }
    }
    void cleanup()
    {
        m_window.reset();
    }

    void theRimFlashesOnceAndTheHubSaysWhy()
    {
        m_view->setProperty("motionScale", 1.0);
        QVariant ok;
        QMetaObject::invokeMethod(m_window.get(), "summon", Q_RETURN_ARG(QVariant, ok));
        QVERIFY(ok.toBool());
        QTest::qWait(700); // open and at rest
        QVERIFY(!sign());
        const auto heard = [this] {
            return m_window->property("heard").toStringList();
        };
        const qsizetype before = heard().size();

        choose(1);
        QQuickItem *flash = sign();
        QVERIFY(flash);
        // At the study's strength, not a third of it as the slice is.
        QVERIFY2(strength(flash) > 0.6, qPrintable(QString::number(strength(flash))));
        QVERIFY(flash->width() > 0);
        QTest::qWait(100);
        if (const QString dir = qEnvironmentVariable("TICKTOCK_TEST_PICTURES"); !dir.isEmpty()) {
            m_window->grabWindow().save(dir + u"/refused.png"_s);
        }
        QTRY_VERIFY_WITH_TIMEOUT(!sign(), 1500);
        QCOMPARE(heard().mid(before), QStringList{u"Music, Not available: Nothing is playing"_s});
        QCOMPARE(m_pie->property("hubLabel").toString(), u"Music"_s);
        QVERIFY(m_pie->property("open").toBool());

        // Tried again: seen and heard again.
        choose(1);
        QVERIFY(sign());
        QCOMPARE(heard().size(), before + 2);
        QCOMPARE(heard().last(), u"Music, Not available: Nothing is playing"_s);
        // Its time is over: the hub reads the pie, which nobody has to hear.
        QTRY_COMPARE_WITH_TIMEOUT(m_pie->property("hubLabel").toString(), u"Pie"_s, 4000);
        QCOMPARE(heard().size(), before + 2);
        // The next aim is heard as ever.
        QMetaObject::invokeMethod(m_pie, "step", Q_ARG(int, 1));
        QCOMPARE(heard().last(), u"Apps"_s);
    }

    void withEffectsOffTheSignStands()
    {
        m_view->setProperty("motionScale", 0.0);
        QVariant ok;
        QMetaObject::invokeMethod(m_window.get(), "summon", Q_RETURN_ARG(QVariant, ok));
        QVERIFY(ok.toBool());
        QTest::qWait(100);
        choose(1);
        QTest::qWait(150);
        QVERIFY(sign());
        QVERIFY(strength(sign()) > 0.75); // no fade
        QTRY_VERIFY_WITH_TIMEOUT(!sign(), 1500);
    }
};

QTEST_MAIN(RefusedLookTest)
#include "refused_look_test.moc"
