// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A texture fill out of sight costs nothing (texturefill.h). Every slice has
// one, hidden in a theme without grain (Ember), and a settled zoom changes a
// dozen of its values. Qt leaves a hidden item's node out of the scene, but
// still asks the item for one: QQuickPaintedItem made and cleared an image of
// the fill's size and painted it, on the render thread while the GUI thread
// waited. On the Dell that held a zoom's settle frame back 10 to 25 ms, more
// the larger the pie, so zooming in hitched more than zooming out
// (2026-12-17).
//
// The fill is built into this test, to count its paint() calls. Run with
// QT_QUICK_BACKEND=rhi QSG_RHI_BACKEND=null, where Qt Quick paints such an
// item as it syncs, as on a GPU.
#include "texturefill.h"

#include <QElapsedTimer>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QtTest>

#include <atomic>

namespace
{
/// A fill that counts how often it is painted (on the render thread).
class CountedFill : public TextureFill
{
public:
    using TextureFill::TextureFill;
    void paint(QPainter *painter) override
    {
        ++painted;
        TextureFill::paint(painter);
    }
    std::atomic<int> painted = 0;
};
} // namespace

class TextureFillTest : public QObject
{
    Q_OBJECT

    QScopedPointer<QQuickWindow> m_window;
    CountedFill *m_fill = nullptr;
    std::atomic<int> m_frames = 0;

    /// Lets `n` frames pass: a picture at rest draws none by itself.
    void frames(int n)
    {
        const int until = m_frames + n;
        QElapsedTimer waited;
        waited.start();
        while (m_frames < until && waited.elapsed() < 5000) {
            m_window->update();
            QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents, 20);
        }
        QVERIFY2(m_frames >= until, "no frames");
    }

private Q_SLOTS:
    void init()
    {
        m_window.reset(new QQuickWindow);
        m_window->resize(400, 400);
        m_frames = 0;
        connect(m_window.get(), &QQuickWindow::afterSynchronizing, m_window.get(), [this] { ++m_frames; }, Qt::DirectConnection);
        m_fill = new CountedFill(m_window->contentItem());
        m_fill->setVisible(false);
        m_fill->setSource(QUrl::fromLocalFile(QStringLiteral(PETAL_DIR "/textures/paper-grain.png")));
        m_fill->setStrength(0.1);
        m_fill->setCenterX(200);
        m_fill->setCenterY(200);
        m_fill->setOuterRadius(150);
        m_fill->setInnerRadius(40);
        m_fill->setOuterTo(45);
        m_fill->setInnerTo(45);
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        if (m_window->rendererInterface()->graphicsApi() != QSGRendererInterface::Null)
            QSKIP("run with QT_QUICK_BACKEND=rhi QSG_RHI_BACKEND=null: other renderers paint such an item later, or not at all when hidden");
    }
    void cleanup()
    {
        m_fill = nullptr;
        m_window.reset();
    }

    void aHiddenFillIsNotPainted()
    {
        frames(3);
        QCOMPARE(m_fill->painted.load(), 0);
        // A zoom settling: every value of its sector changes.
        m_fill->setCenterX(240);
        m_fill->setCenterY(240);
        m_fill->setOuterRadius(180);
        m_fill->setInnerRadius(48);
        frames(3);
        QCOMPARE(m_fill->painted.load(), 0);
    }
    void itIsPaintedAsItShows()
    {
        // Changed while hidden, then shown: painted at once, at its new size,
        // so the count above is not of a fill that never paints.
        frames(2);
        m_fill->setOuterRadius(180);
        frames(2);
        QCOMPARE(m_fill->painted.load(), 0);
        m_fill->setVisible(true);
        frames(2);
        QCOMPARE(m_fill->painted.load(), 1);
        QVERIFY(m_fill->isReady());
        QVERIFY2(qAbs(m_fill->y() - (200 - 180 - 1)) < 0.01, qPrintable(QString::number(m_fill->y())));
        // Hidden again, it keeps the picture it has and paints no other.
        m_fill->setVisible(false);
        m_fill->setOuterRadius(120);
        frames(2);
        QCOMPARE(m_fill->painted.load(), 1);
    }
};

QTEST_MAIN(TextureFillTest)
#include "texture_fill_test.moc"
