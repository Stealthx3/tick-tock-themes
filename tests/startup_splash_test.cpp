// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's Plasma splash (startup/), as ksplashqml drives it: the root's
// `stage` goes from 1 to 5, and the process quits at 6. Ember, which fades in
// from black, and Ember Still, its reduced-motion version, which does not.

#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <cmath>

// Geometry.js's unitFor(): a share of the height at a scale of 1, else the scale.
static double radiusIn(const QQuickView &view)
{
    return 150 * (view.devicePixelRatio() == 1 ? std::max(2 / 3.0, view.height() / 1080.0) : 1);
}

class StartupSplashTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;

    void write(const QByteArray &ticktockrc)
    {
        QFile file(m_config.filePath(QStringLiteral("ticktockrc")));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(ticktockrc);
    }
    void writeGlobals(const QByteArray &kdeglobals)
    {
        QFile file(m_config.filePath(QStringLiteral("kdeglobals")));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(kdeglobals);
    }
    static QQuickItem *find(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name)
            return item;
        const QList<QQuickItem *> children = item->childItems();
        for (QQuickItem *child : children) {
            if (QQuickItem *found = find(child, name))
                return found;
        }
        return nullptr;
    }
    static QQuickItem *load(QQuickView &view, const char *id, const QSize &size = {1280, 720})
    {
        view.engine()->addImportPath(QStringLiteral(QML_IMPORT_DIR));
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(size);
        view.setSource(QUrl::fromLocalFile(QStringLiteral(PACKAGES "/") + QLatin1String(id) + QStringLiteral("/contents/splash/Splash.qml")));
        return view.status() == QQuickView::Ready ? view.rootObject() : nullptr;
    }
    QQuickItem *show(QQuickView &view, const char *id, const QSize &size = {1280, 720})
    {
        if (!load(view, id, size))
            return nullptr;
        view.show();
        return QTest::qWaitForWindowExposed(&view) ? view.rootObject() : nullptr;
    }
    // The mean grey of the frame's top left corner: only the backdrop is there.
    static double corner(const QImage &frame)
    {
        const QRect area(0, 0, frame.width() / 8, frame.height() / 8);
        double sum = 0;
        for (int y = area.top(); y <= area.bottom(); ++y) {
            for (int x = area.left(); x <= area.right(); ++x)
                sum += qGray(frame.pixel(x, y));
        }
        return sum / (area.width() * area.height());
    }
    static int brightest(const QImage &frame)
    {
        int most = 0;
        for (int y = 0; y < frame.height(); ++y) {
            for (int x = 0; x < frame.width(); ++x)
                most = std::max(most, qGray(frame.pixel(x, y)));
        }
        return most;
    }
    // How the splash comes onto the screen: the cover's opacity from the first
    // frame on, in milliseconds after it.
    struct Opening {
        double atFirstFrame = -1;
        QList<QPair<qint64, double>> steps;
        bool movedEarly = false;
        qint64 over = -1;
    };
    static bool open(QQuickView &view, Opening &o)
    {
        QQuickItem *root = view.rootObject();
        QQuickItem *cover = find(root, QStringLiteral("cover")), *dial = find(root, QStringLiteral("dial"));
        if (!cover || !dial)
            return false;
        QElapsedTimer clock;
        QObject::connect(
            &view,
            &QQuickWindow::frameSwapped,
            cover,
            [&o, &clock, cover] {
                if (!clock.isValid()) {
                    clock.start();
                    o.atFirstFrame = cover->opacity();
                }
            },
            Qt::DirectConnection);
        QObject::connect(cover, &QQuickItem::opacityChanged, cover, [&o, &clock, cover] {
            o.steps << qMakePair(clock.isValid() ? clock.elapsed() : -1, cover->opacity());
            if (cover->opacity() == 0)
                o.over = clock.elapsed();
        });
        QObject::connect(dial, &QQuickItem::yChanged, dial, [&o, cover] { o.movedEarly = o.movedEarly || cover->opacity() > 0; });
        view.show();
        if (!QTest::qWaitForWindowExposed(&view))
            return false;
        // The fade, and the move after it, are over.
        const bool done = QTest::qWaitFor([&] { return !cover->isVisible() && root->property("home").toDouble() == 1.0; }, 5000);
        QObject::disconnect(&view, nullptr, cover, nullptr);
        QObject::disconnect(cover, nullptr, cover, nullptr);
        QObject::disconnect(dial, nullptr, dial, nullptr);
        return done;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_config.path()));
        QQuickView view;
        if (!show(view, "org.ticktock.ember.desktop")) {
            for (const QQmlError &error : view.errors()) {
                if (error.description().contains(QLatin1String("org.kde.kirigami")))
                    QSKIP("Kirigami is not installed");
            }
            QFAIL(qPrintable(view.errors().value(0).toString()));
        }
    }

    // The dial comes from the login screen's place to the middle, then the
    // ring fills a sixth per stage, and never says done while it waits.
    void theRingFollowsTheStages()
    {
        QQuickView view;
        QQuickItem *root = show(view, "org.ticktock.ember.desktop");
        QVERIFY(root);
        QVERIFY(!root->property("still").toBool());
        QQuickItem *dial = find(root, QStringLiteral("dial"));
        QVERIFY(dial);
        for (int stage = 1; stage <= 3; ++stage)
            root->setProperty("stage", stage); // at once, as on Wayland
        QVERIFY(dial->y() < 0.3 * view.height());
        QTRY_COMPARE(root->property("home").toDouble(), 1.0);
        QVERIFY(std::abs(dial->y() - 0.463 * view.height()) < 1);
        QVERIFY(std::abs(dial->property("radius").toDouble() - radiusIn(view)) < 0.01);
        QTRY_VERIFY(dial->property("fill").toDouble() >= 0.5);
        QTest::qWait(300);
        QVERIFY2(dial->property("fill").toDouble() < 3.8 / 6, qPrintable(QString::number(dial->property("fill").toDouble())));
        // The hand glides after the ring.
        QTRY_VERIFY(std::abs(dial->property("shown").toDouble() - dial->property("fill").toDouble()) < 0.02);
        const double before = dial->property("fill").toDouble();
        root->setProperty("stage", 4);
        QTRY_VERIFY(dial->property("fill").toDouble() >= 4 / 6.0);
        root->setProperty("stage", 5);
        QTRY_VERIFY(dial->property("fill").toDouble() >= 5 / 6.0);
        QVERIFY(dial->property("fill").toDouble() > before && dial->property("fill").toDouble() < 0.99);
    }

    // After the black between the login and the session, Ember fades in from
    // black as the login screen did: its first frame is black, and in the
    // login screen's 240 ms, on its straight line, the splash is all there.
    // Only then does the dial move.
    void emberFadesInFromBlack()
    {
        QQuickView still;
        QVERIFY(show(still, "org.ticktock.ember.still.desktop"));
        const double backdrop = corner(still.grabWindow());
        QVERIFY2(backdrop > 4, qPrintable(QString::number(backdrop)));

        QQuickView view;
        QQuickItem *root = load(view, "org.ticktock.ember.desktop");
        QVERIFY(root);
        QVERIFY(!root->property("still").toBool());
        QQuickItem *cover = find(root, QStringLiteral("cover"));
        QVERIFY(cover);
        QCOMPARE(cover->size(), QSizeF(1280, 720));
        QCOMPARE(cover->opacity(), 1.0);
        QVERIFY(cover->isVisible());
        root->setProperty("stage", 3); // at once, as on Wayland
        // The first frame, drawn before the window is on the screen.
        const QImage first = view.grabWindow();
        QVERIFY(!first.isNull());
        QVERIFY2(brightest(first) <= 2, qPrintable(QString::number(brightest(first))));
        // A slow start: the window is on the screen well after the splash was
        // made. The fade waits for it.
        QTest::qWait(500);
        QCOMPARE(cover->opacity(), 1.0);

        Opening o;
        QVERIFY(open(view, o));
        QCOMPARE(o.atFirstFrame, 1.0); // nothing faded before a frame was there
        QVERIFY(!o.movedEarly);
        QVERIFY2(o.steps.size() > 3, qPrintable(QString::number(o.steps.size()))); // a fade, not a cut
        // As long as the login screen's fade: 240 ms, more only where the
        // machine is slow.
        qInfo("the fade: %d steps, over %lld ms after the first frame", int(o.steps.size()), o.over);
        QVERIFY2(o.over >= 200 && o.over < 2000, qPrintable(QString::number(o.over)));
        // And its curve, a straight line: each step where 240 ms from the first
        // step's say it is.
        const auto [t0, o0] = o.steps.constFirst();
        for (const auto &[t, opacity] : std::as_const(o.steps)) {
            if (opacity <= 0)
                continue;
            const double line = o0 - (t - t0) / 240.0;
            QVERIFY2(std::abs(opacity - line) < 0.15, qPrintable(QStringLiteral("%1 at %2 ms, the line says %3").arg(opacity).arg(t - t0).arg(line)));
        }
        // At its end, the splash in full: as bright as Ember Still's.
        QCOMPARE(cover->opacity(), 0.0);
        QVERIFY(std::abs(corner(view.grabWindow()) - backdrop) < 1);
        // And it went on to its stages.
        QTRY_VERIFY(find(root, QStringLiteral("dial"))->property("fill").toDouble() >= 0.5);
    }

    // Ember Still is there at once: no fade from black.
    void stillIsThereAtOnce()
    {
        QQuickView view;
        QQuickItem *root = load(view, "org.ticktock.ember.still.desktop");
        QVERIFY(root);
        QQuickItem *cover = find(root, QStringLiteral("cover"));
        QVERIFY(cover);
        QVERIFY(!cover->isVisible());
        const QImage first = view.grabWindow();
        QVERIFY(!first.isNull());
        const double backdrop = corner(first);
        QVERIFY2(backdrop > 4, qPrintable(QString::number(backdrop)));
        Opening o;
        QVERIFY(open(view, o));
        QCOMPARE(o.atFirstFrame, 0.0);
        QVERIFY(o.steps.isEmpty());
        QVERIFY(!cover->isVisible());
        QVERIFY(std::abs(corner(view.grabWindow()) - backdrop) < 1);
    }

    // Ember Still: the dial is in its place from the first frame.
    void stillDoesNotMove()
    {
        QQuickView view;
        QQuickItem *root = show(view, "org.ticktock.ember.still.desktop");
        QVERIFY(root);
        QVERIFY(root->property("still").toBool());
        QQuickItem *dial = find(root, QStringLiteral("dial"));
        QVERIFY(dial && dial->property("still").toBool());
        root->setProperty("stage", 3);
        for (int i = 0; i < 20; ++i) {
            QVERIFY(std::abs(dial->y() - 0.463 * view.height()) < 1);
            QVERIFY(std::abs(dial->property("radius").toDouble() - radiusIn(view)) < 0.01);
            QTest::qWait(20);
        }
        QTRY_VERIFY(dial->property("fill").toDouble() >= 0.5);
    }

    // Ember keeps still too where animations are disabled: Plasma's global
    // animation speed at 0, or before the move Tick-Tock's old
    // [Animation] AllEffects off (which is then copied into Plasma's).
    void emberFollowsTheReducedMotionSetting_data()
    {
        QTest::addColumn<QByteArray>("ticktockrc");
        QTest::addColumn<QByteArray>("kdeglobals");
        QTest::newRow("plasma") << QByteArray() << QByteArray("[KDE]\nAnimationDurationFactor=0\n");
        QTest::newRow("before the move") << QByteArray("[Animation]\nAllEffects=off\n") << QByteArray();
    }
    void emberFollowsTheReducedMotionSetting()
    {
        QFETCH(QByteArray, ticktockrc);
        QFETCH(QByteArray, kdeglobals);
        write(ticktockrc);
        writeGlobals(kdeglobals);
        {
            QQuickView view;
            QQuickItem *root = show(view, "org.ticktock.ember.desktop");
            QVERIFY(root);
            if (!HAVE_KCONFIG)
                QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
            QVERIFY(root->property("still").toBool());
        }
        write("");
        writeGlobals("");
    }

    // The word under the dial: its letters, centred under it, on one line.
    void theWordIsCentredUnderTheDial_data()
    {
        QTest::addColumn<QSize>("size");
        QTest::newRow("1280x720") << QSize(1280, 720);
        QTest::newRow("small, 800x600") << QSize(800, 600);
    }
    void theWordIsCentredUnderTheDial()
    {
        QFETCH(QSize, size);
        for (const char *id : {"org.ticktock.ember.desktop", "org.ticktock.ember.still.desktop"}) {
            QQuickView view;
            QQuickItem *root = show(view, id, size);
            QVERIFY(root);
            QTRY_COMPARE(root->property("home").toDouble(), 1.0);
            QTRY_VERIFY(!find(root, QStringLiteral("cover"))->isVisible());
            QQuickItem *label = find(root, QStringLiteral("label")), *dial = find(root, QStringLiteral("dial"));
            QVERIFY(label && dial);
            QCOMPARE(label->property("text").toString(), QStringLiteral("Tick-Tock"));
            // As drawn: the first and last column with light in them, below the dial.
            const QImage frame = view.grabWindow();
            const qreal dpr = frame.devicePixelRatio();
            const QRect band(0, int(label->y() * dpr), frame.width(), int(label->height() * dpr));
            QVERIFY(frame.rect().contains(band));
            int left = -1, right = -1;
            for (int x = 0; x < frame.width(); ++x) {
                for (int y = band.top(); y <= band.bottom(); ++y) {
                    if (qGray(frame.pixel(x, y)) > 120) {
                        left = left < 0 ? x : left;
                        right = x;
                        break;
                    }
                }
            }
            QVERIFY(left > 0);
            QVERIFY2(std::abs((left + right + 1) / 2.0 - dial->x() * dpr) <= 1.5 * dpr, qPrintable(QStringLiteral("letters %1 to %2, the dial at %3").arg(left).arg(right).arg(dial->x() * dpr)));
            QVERIFY(label->y() > dial->y() + dial->property("radius").toDouble());
        }
    }

    // The dial has the login screen's rule: at a scale of 1 a share of the height.
    void theDialIsAShareOfTheHeight()
    {
        QQuickView view;
        QQuickItem *root = show(view, "org.ticktock.ember.still.desktop", QSize(2560, 1440));
        QVERIFY(root);
        if (view.height() != 1440)
            QSKIP("no room for a window this high here");
        QVERIFY(std::abs(find(root, QStringLiteral("dial"))->property("radius").toDouble() - radiusIn(view)) < 0.01);
    }

    // Its amber is the theme's accent.
    void theAmberIsTheThemes()
    {
        QFile theme(QStringLiteral(THEMES_DIR "/ember/theme.json")), geometry(QStringLiteral(GEOMETRY));
        QVERIFY(theme.open(QIODevice::ReadOnly) && geometry.open(QIODevice::ReadOnly));
        const QString accent = QJsonDocument::fromJson(theme.readAll()).object().value(QStringLiteral("colors")).toObject().value(QStringLiteral("accent")).toString().left(7);
        QCOMPARE(geometry.readAll().toLower().count(accent.toLower().toUtf8()), 3); // ticks, hand, hub
    }

    // TICKTOCK_THEMES_SNAPSHOT_DIR=<dir>: key frames of both, for people.
    void keyFrames()
    {
        const QByteArray dir = qgetenv("TICKTOCK_THEMES_SNAPSHOT_DIR");
        if (dir.isEmpty())
            QSKIP("set TICKTOCK_THEMES_SNAPSHOT_DIR to save frames");
        const struct { const char *id, *name; } themes[] = {{"org.ticktock.ember.desktop", "ember"}, {"org.ticktock.ember.still.desktop", "ember-still"}};
        for (const auto &t : themes) {
            QQuickView view;
            QQuickItem *root = load(view, t.id, QSize(1920, 1080));
            QVERIFY(root);
            QQuickItem *cover = find(root, QStringLiteral("cover"));
            QVERIFY(cover);
            root->setProperty("stage", 3);
            const auto save = [&](const QString &name) {
                return view.grabWindow().save(QStringLiteral("%1/%2-%3.png").arg(QString::fromLocal8Bit(dir), QLatin1String(t.name), name));
            };
            QVERIFY(save(QStringLiteral("first")));
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            // The fade from black, by how far it is (a grab is slow enough here
            // to hold the animation up, so not by the clock).
            for (const double left : {0.75, 0.5, 0.25}) {
                if (!cover->isVisible())
                    break;
                QTRY_VERIFY(cover->opacity() <= left);
                QVERIFY(save(QStringLiteral("fade-%1").arg(qRound(100 * (1 - cover->opacity())), 3, 10, QLatin1Char('0'))));
            }
            QTRY_VERIFY(!cover->isVisible());
            // Then the move and the stages, in milliseconds after the fade.
            QElapsedTimer clock;
            clock.start();
            for (const int at : {0, 300, 600, 1200, 1700, 2600}) {
                if (at == 1200)
                    root->setProperty("stage", 4);
                if (at == 1700)
                    root->setProperty("stage", 5);
                while (clock.elapsed() < at)
                    QTest::qWait(1);
                QVERIFY(save(QStringLiteral("after-%1").arg(at, 4, 10, QLatin1Char('0'))));
            }
        }
    }
};

QTEST_MAIN(StartupSplashTest)
#include "startup_splash_test.moc"
