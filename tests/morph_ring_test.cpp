// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The morph's ring (MorphRing.qml): it keeps moving while the GUI thread is
// blocked, builds nothing per frame, and says so where it cannot be drawn.
//
// Runs on Qt's null graphics backend with the threaded render loop: the real
// scene graph and the real render thread, with no GPU (tests/CMakeLists.txt).

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTest>
#include <QThread>

#include <atomic>
#include <memory>

using namespace Qt::StringLiterals;

class MorphRingTest : public QObject
{
    Q_OBJECT

    QQmlEngine m_engine;
    std::unique_ptr<QQuickWindow> m_window;
    QQuickItem *m_ring = nullptr;
    std::atomic<int> m_rendered{0};
    std::atomic<int> m_synced{0};

    bool compiledIn()
    {
        QQmlComponent c(&m_engine);
        c.setData("import QtQml\nimport org.ticktock.themes\nQtObject { property bool yes: ModuleInfo.shaders }", QUrl());
        const std::unique_ptr<QObject> o(c.create());
        return o && o->property("yes").toBool();
    }
    /// Lets one frame go out, as the morph's host must before it makes the control.
    void oneFrame()
    {
        const int before = m_synced;
        m_window->update();
        QTRY_VERIFY_WITH_TIMEOUT(m_synced > before, 5000);
    }

private Q_SLOTS:
    void init()
    {
        m_engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
        QQmlComponent c(&m_engine);
        c.setData(R"(
            import QtQuick
            import org.ticktock.themes
            Window {
                id: win
                width: 600; height: 600; visible: true
                readonly property var slices: [0, 1, 2, 3, 4, 5, 6, 7].map(i => ({ from: i * 45 - 22.5, to: i * 45 + 22.5, center: i * 45 }))
                property alias ring: ring
                property alias sweep: sweep
                Rectangle { id: part; width: 600; height: 600; radius: 300 }
                MorphSweep {
                    id: sweep
                    part: part
                    center: Qt.point(300, 300); radius: 150
                    angle: 45; halfFrom: 22.5
                    opens: Qt.vector2d(0.05, 0.8)
                }
                MorphRing {
                    id: ring
                    theme: ActiveTheme.theme
                    from: ({ x: 300, y: 300, radius: 150, hubRadius: 54, innerRadius: 54, span: 360, slices: win.slices })
                    slice: win.slices[1]
                    to: ({ x: 320, y: 300, radius: 172, hubRadius: 60 })
                }
            })", QUrl(u"qrc:/morph"_s));
        m_window.reset(qobject_cast<QQuickWindow *>(c.create()));
        QVERIFY2(m_window, qPrintable(c.errorString()));
        m_ring = m_window->property("ring").value<QQuickItem *>();
        QVERIFY(m_ring);
        connect(m_window.get(), &QQuickWindow::afterSynchronizing, this, [this] { ++m_synced; }, Qt::DirectConnection);
        connect(m_window.get(), &QQuickWindow::afterRendering, this, [this] {
            ++m_rendered;
            // A display's pace. Without one the null backend draws tens of
            // thousands of frames a second, an animation takes the same step
            // in each, and it is over in a moment.
            QThread::msleep(8);
        }, Qt::DirectConnection);
        oneFrame();
    }
    void cleanup()
    {
        m_window.reset();
    }

    void itSaysWhetherItCanBeDrawn()
    {
        const bool software = m_window->rendererInterface()->graphicsApi() == QSGRendererInterface::Software;
        QCOMPARE(m_ring->property("usable").toBool(), compiledIn() && !software);
    }

    void itKeepsMovingWhileTheGuiThreadIsBlocked()
    {
        if (!m_ring->property("usable").toBool()) {
            QSKIP("no shaders here: the morph is a cross-fade");
        }
        QMetaObject::invokeMethod(m_ring, "gather");
        oneFrame();
        const int before = m_rendered;
        QTest::qSleep(300); // the control being made
        const int drawn = m_rendered - before;
        QMetaObject::invokeMethod(m_ring, "stop");
        // Frames, not the clock: stop() writes the animator's end value back,
        // however far it came. That the picture moves in them was measured on
        // a GPU (docs/status, 2026-12-16).
        qInfo("%d frames drawn in 300 ms of a blocked GUI thread", drawn);
        QVERIFY2(drawn >= 5, "no frames while the GUI thread was blocked");
    }

    void startedWithTheBlockItCannotMove()
    {
        // Why the control's view is made after one frame, and not at once.
        if (!m_ring->property("usable").toBool()) {
            QSKIP("no shaders here: the morph is a cross-fade");
        }
        const int before = m_rendered;
        QMetaObject::invokeMethod(m_ring, "gather");
        QTest::qSleep(300);
        QVERIFY(m_rendered - before <= 1);
    }

    void aPartIsUncoveredAndThenItself()
    {
        auto *sweep = m_window->property("sweep").value<QQuickItem *>();
        QVERIFY(!sweep->isVisible()); // at rest the part is drawn as it is
        QMetaObject::invokeMethod(sweep, "cover");
        // Where it cannot be drawn, the part stays as it is.
        QCOMPARE(sweep->isVisible(), m_ring->property("usable").toBool());
        QMetaObject::invokeMethod(sweep, "become");
        oneFrame();
        QMetaObject::invokeMethod(sweep, "settle");
        QVERIFY(!sweep->isVisible());
        QCOMPARE(sweep->property("becomeAt").toDouble(), 1.0);
        QMetaObject::invokeMethod(sweep, "giveBack");
        QCOMPARE(sweep->isVisible(), m_ring->property("usable").toBool());
        oneFrame();
        QCOMPARE(sweep->property("status").toInt() == 2, false); // ShaderEffect.Error
        QMetaObject::invokeMethod(sweep, "settle");
    }

    void itEndsHidden()
    {
        if (!m_ring->property("usable").toBool()) {
            QSKIP("no shaders here: the morph is a cross-fade");
        }
        for (const char *way : {"become", "giveBack"}) {
            QMetaObject::invokeMethod(m_ring, "gather");
            QVERIFY(m_ring->isVisible());
            oneFrame();
            QMetaObject::invokeMethod(m_ring, way);
            QTRY_VERIFY_WITH_TIMEOUT(!m_ring->isVisible(), 5000);
        }
        QMetaObject::invokeMethod(m_ring, "gather");
        QMetaObject::invokeMethod(m_ring, "stop");
        QVERIFY(!m_ring->isVisible());
    }
};

QTEST_MAIN(MorphRingTest)
#include "morph_ring_test.moc"
