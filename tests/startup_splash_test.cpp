// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Ember's Plasma splash (startup/), as ksplashqml drives it: the root's
// `stage` goes from 1 to 5, and the process quits at 6. Ember, and Ember Still,
// its reduced-motion version.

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
    QQuickItem *show(QQuickView &view, const char *id, const QSize &size = {1280, 720})
    {
        view.engine()->addImportPath(QStringLiteral(QML_IMPORT_DIR));
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.resize(size);
        view.setSource(QUrl::fromLocalFile(QStringLiteral(PACKAGES "/") + QLatin1String(id) + QStringLiteral("/contents/splash/Splash.qml")));
        if (view.status() != QQuickView::Ready)
            return nullptr;
        view.show();
        return QTest::qWaitForWindowExposed(&view) ? view.rootObject() : nullptr;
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
        QVERIFY(std::abs(dial->property("radius").toDouble() - 150 / view.devicePixelRatio()) < 0.01);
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

    // Ember Still: the dial is in its place from the first frame, and fades.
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
            QVERIFY(std::abs(dial->property("radius").toDouble() - 150 / view.devicePixelRatio()) < 0.01);
            QTest::qWait(20);
        }
        QTRY_VERIFY(dial->property("fill").toDouble() >= 0.5);
    }

    // Ember keeps still too where Tick-Tock's animations are disabled.
    void emberFollowsTheReducedMotionSetting()
    {
        write("[Animation]\nAllEffects=off\n");
        QQuickView view;
        QQuickItem *root = show(view, "org.ticktock.ember.desktop");
        QVERIFY(root);
        if (!HAVE_KCONFIG)
            QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
        QVERIFY(root->property("still").toBool());
        write("");
    }

    // The dial is as large as Plymouth's, in device pixels: 300 across, and 600
    // from 1440 high.
    void theDialIsPlymouthsSize()
    {
        QQuickView view;
        QQuickItem *root = show(view, "org.ticktock.ember.still.desktop", QSize(2560, 1440));
        QVERIFY(root);
        if (view.height() != 1440)
            QSKIP("no room for a window this high here");
        QCOMPARE(find(root, QStringLiteral("dial"))->property("radius").toDouble(), 300 / view.devicePixelRatio());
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
            QElapsedTimer clock;
            QQuickItem *root = show(view, t.id, QSize(1920, 1080));
            QVERIFY(root);
            clock.start();
            root->setProperty("stage", 3);
            for (const int at : {200, 400, 700, 900, 1200, 1800, 2300, 3200}) {
                if (at == 1800)
                    root->setProperty("stage", 4);
                if (at == 2300)
                    root->setProperty("stage", 5);
                while (clock.elapsed() < at)
                    QTest::qWait(1);
                QVERIFY(view.grabWindow().save(QStringLiteral("%1/%2-%3.png").arg(QString::fromLocal8Bit(dir), QLatin1String(t.name)).arg(at, 4, 10, QLatin1Char('0'))));
            }
        }
    }
};

QTEST_MAIN(StartupSplashTest)
#include "startup_splash_test.moc"
