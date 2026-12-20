// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// FeedbackSounds plays through the process's sound backend when one is
// installed (soundbackend.h): found by TICKTOCK_SOUND_PLUGIN here, a fake that
// records what it is asked.

#include <QGuiApplication>
#include <QPluginLoader>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <cmath>

class FeedbackBackendTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;
    QQmlEngine *m_engine = nullptr;

    QStringList calls()
    {
        QPluginLoader loader(QStringLiteral(FAKE_PLUGIN));
        return loader.instance() ? loader.instance()->property("calls").toStringList() : QStringList{QStringLiteral("(no plugin)")};
    }

    /// What the loops were last set to, "volume" or "rate"; -1 for never.
    double last(const char *what, qsizetype from)
    {
        const QStringList all = calls().mid(from).filter(QStringLiteral(" %1 ").arg(QLatin1String(what)));
        return all.isEmpty() ? -1 : all.last().section(QLatin1Char(' '), -1).toDouble();
    }
    QObject *player(const QByteArray &properties = {})
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { theme: ActiveTheme.theme; " + properties + " }", QUrl(QStringLiteral("file:///slide.qml")));
        return component.create();
    }
    static void slide(QObject *sounds, double amount)
    {
        QMetaObject::invokeMethod(sounds, "slide", Q_ARG(qreal, amount), Q_ARG(QString, QStringLiteral("controls")));
    }
    /// Moves from one amount to another over `steps` moves 8 ms apart.
    static void slideFrom(QObject *sounds, double from, double to, int steps)
    {
        for (int i = 1; i <= steps; ++i) {
            slide(sounds, from + (to - from) * i / steps);
            QTest::qWait(8);
        }
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        qputenv("TICKTOCK_SOUND_PLUGIN", FAKE_PLUGIN);
        m_engine = new QQmlEngine(this);
        m_engine->addImportPath(QStringLiteral(QML_IMPORT_DIR));
    }

    // The theme's sounds are loaded into the backend once, and play() hands
    // it the event's sound at the volume played() reports.
    void soundsGoThroughTheBackend()
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { theme: ActiveTheme.theme }", QUrl(QStringLiteral("file:///sounds.qml")));
        QScopedPointer<QObject> sounds(component.create());
        QVERIFY2(sounds, qPrintable(component.errorString()));
        QVERIFY(sounds->property("audioAvailable").toBool());
        QTRY_VERIFY(calls().filter(QStringLiteral("load ")).size() >= 3);
        const int loads = int(calls().filter(QStringLiteral("load ")).size());
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        bool ok = false;
        QMetaObject::invokeMethod(sounds.data(), "play", Q_RETURN_ARG(bool, ok), Q_ARG(QString, QStringLiteral("open")));
        QVERIFY(ok);
        QCOMPARE(played.size(), 1);
        QVERIFY(played.at(0).at(3).toBool()); // audible
        const QString file = played.at(0).at(1).toUrl().fileName();
        const QString expected = QStringLiteral("play %1 %2").arg(file).arg(played.at(0).at(2).toDouble(), 0, 'f', 3);
        QVERIFY2(calls().contains(expected), qPrintable(expected + QStringLiteral(" not in ") + calls().join(QStringLiteral("; "))));
        // A second player in the process reuses the loaded sounds' handles:
        // the backend is asked again, and keeps one copy itself.
        QQmlComponent second(m_engine);
        second.setData("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { theme: ActiveTheme.theme }", QUrl(QStringLiteral("file:///sounds2.qml")));
        QScopedPointer<QObject> other(second.create());
        QVERIFY(other);
        QTRY_VERIFY(calls().filter(QStringLiteral("load ")).size() >= 2 * loads);
    }

    // Muted: reported, but the backend is not asked to play.
    void aMutedPlayerDoesNotPlay()
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { theme: ActiveTheme.theme; muted: true }", QUrl(QStringLiteral("file:///muted.qml")));
        QScopedPointer<QObject> sounds(component.create());
        QVERIFY(sounds);
        QTRY_VERIFY(!calls().filter(QStringLiteral("load ")).isEmpty());
        const int before = int(calls().filter(QStringLiteral("play ")).size());
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        QMetaObject::invokeMethod(sounds.data(), "play", Q_ARG(QString, QStringLiteral("select")));
        QCOMPARE(played.size(), 1);
        QVERIFY(!played.at(0).at(3).toBool());
        QCOMPARE(int(calls().filter(QStringLiteral("play ")).size()), before);
    }

    // LoopSound (the Table's ambiance) loops in the backend: loaded once,
    // silent until it plays, every volume handed on, paused at 0, a new
    // source a new loop, and the loop ended with the player.
    void aLoopPlaysInTheBackend()
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nLoopSound { source: ActiveTheme.theme.ambiance.url; volume: 0.5 }",
                          QUrl(QStringLiteral("file:///loop.qml")));
        QScopedPointer<QObject> loop(component.create());
        QVERIFY2(loop, qPrintable(component.errorString()));
        QVERIFY(loop->property("available").toBool());
        const QString file = loop->property("source").toUrl().fileName();
        QVERIFY2(file.endsWith(QLatin1String(".wav")), qPrintable(file));
        const QStringList started = calls().filter(QStringLiteral("loop "));
        QVERIFY2(started.contains(QStringLiteral("loop 0 %1").arg(file)), qPrintable(started.join(QStringLiteral("; "))));
        QCOMPARE(started.last(), QStringLiteral("loop 0 volume 0.000")); // not playing yet
        QVERIFY(loop->setProperty("playing", true));
        QCOMPARE(calls().last(), QStringLiteral("loop 0 volume 0.500"));
        QVERIFY(loop->setProperty("volume", 0.125));
        QCOMPARE(calls().last(), QStringLiteral("loop 0 volume 0.125"));
        QVERIFY(loop->setProperty("playing", false));
        QCOMPARE(calls().last(), QStringLiteral("loop 0 volume 0.000"));
        QVERIFY(loop->setProperty("playing", true));
        // Another theme's: the old loop ends, the new one starts at the volume.
        const QUrl other = QUrl::fromLocalFile(QStringLiteral(THEMES_DIR "/petal/sounds/breeze-through-leaves.wav"));
        const int before = int(calls().size());
        QVERIFY(loop->setProperty("source", other));
        QCOMPARE(calls().mid(before),
                 (QStringList{QStringLiteral("loop 0 stop"), QStringLiteral("load breeze-through-leaves.wav"), QStringLiteral("loop 1 breeze-through-leaves.wav"),
                              QStringLiteral("loop 1 volume 0.125")}));
        QVERIFY(loop->property("errorString").toString().isEmpty());
        // None: the loop ends.
        QVERIFY(loop->setProperty("source", QUrl()));
        QCOMPARE(calls().last(), QStringLiteral("loop 1 stop"));
        QVERIFY(loop->setProperty("source", other));
        loop.reset();
        QCOMPARE(calls().last(), QStringLiteral("loop 2 stop"));
        // A file it cannot read: said so, and nothing loops.
        QQmlComponent missing(m_engine);
        missing.setData("import QtQuick\nimport org.ticktock.themes\nLoopSound { source: \"file:///no/such/ambiance.wav\"; playing: true }",
                        QUrl(QStringLiteral("file:///missing.qml")));
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("LoopSound: cannot read")));
        QScopedPointer<QObject> none(missing.create());
        QVERIFY(none);
        QVERIFY(none->property("errorString").toString().contains(QLatin1String("cannot read")));
        QCOMPARE(calls().last(), QStringLiteral("loop 2 stop"));
    }

    // A pulled slice's slide (the maintainer, 2026-12-20): a loop that
    // follows the hand, up in pitch and level toward the notch, quieter at
    // rest, back down with the hand, and silent the moment it ends.
    void aSlideFollowsTheHand()
    {
        QScopedPointer<QObject> sounds(player());
        QVERIFY(sounds);
        QTRY_VERIFY(!calls().filter(QStringLiteral("load glass-rim.wav")).isEmpty());
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        const qsizetype from = calls().size();
        slideFrom(sounds.data(), 0, 0.25, 10);
        QCOMPARE(calls().mid(from).filter(QRegularExpression(QStringLiteral("^loop \\d+ glass-rim"))).size(), 1);
        QCOMPARE(played.size(), 1); // one sound, however many moves
        QCOMPARE(played.at(0).at(0).toString(), QStringLiteral("pull"));
        const double lowRate = last("rate", from), low = last("volume", from);
        QVERIFY2(lowRate > 0.5 && lowRate < 0.61, qPrintable(QString::number(lowRate)));
        QVERIFY(low > 0);
        slideFrom(sounds.data(), 0.25, 0.98, 30);
        const double highRate = last("rate", from), high = last("volume", from);
        QVERIFY2(highRate > 0.95 && highRate < 1, qPrintable(QString::number(highRate)));
        QVERIFY2(high > 1.5 * low, qPrintable(QStringLiteral("%1 then %2").arg(low).arg(high)));
        // The hand stops: quieter, at the same pitch, and not silent.
        QTRY_VERIFY(last("volume", from) < 0.35 * high);
        QVERIFY(last("volume", from) > 0);
        QCOMPARE(last("rate", from), double(QString::number(std::pow(2, 0.98 - 1), 'f', 3).toDouble()));
        // Back: the pitch comes down with it.
        slideFrom(sounds.data(), 0.98, 0.4, 20);
        QTRY_COMPARE(last("rate", from), QString::number(std::pow(2, 0.4 - 1), 'f', 3).toDouble());
        // Snapped or let go: silent at once, in the call, and nothing after;
        // the loop is given back once it has faded.
        const qsizetype end = calls().size();
        QMetaObject::invokeMethod(sounds.data(), "endSlide");
        QCOMPARE(calls().size(), end + 1);
        QVERIFY2(calls().last().endsWith(QLatin1String(" volume 0.000")), qPrintable(calls().last()));
        QTRY_VERIFY(calls().last().endsWith(QLatin1String(" stop")));
        QCOMPARE(calls().size(), end + 2);
        QMetaObject::invokeMethod(sounds.data(), "endSlide"); // over already
        QTest::qWait(50);
        QCOMPARE(calls().size(), end + 2);
        // Gone in mid-slide: so is its loop.
        slideFrom(sounds.data(), 0, 0.5, 8);
        sounds.reset();
        QVERIFY2(calls().last().endsWith(QLatin1String(" stop")), qPrintable(calls().last()));
    }

    // Silent by any of the rules, a slide starts no loop and ticks nothing;
    // one that becomes silent half way goes to 0, and comes back.
    void aSilentSlideIsSilent()
    {
        for (const char *properties : {"muted: true", "volume: 0", "levels: ({ pull: 0 })"}) {
            QScopedPointer<QObject> sounds(player(properties));
            QVERIFY(sounds);
            const qsizetype from = calls().size();
            slideFrom(sounds.data(), 0, 1, 15);
            QMetaObject::invokeMethod(sounds.data(), "endSlide");
            QVERIFY2(calls().size() == from, qPrintable(QLatin1String(properties) + QStringLiteral(": ") + calls().mid(from).join(QStringLiteral("; "))));
        }
        QScopedPointer<QObject> sounds(player());
        const qsizetype from = calls().size();
        slideFrom(sounds.data(), 0, 0.5, 10);
        QVERIFY(last("volume", from) > 0);
        sounds->setProperty("muted", true);
        QTRY_COMPARE(last("volume", from), 0.0);
        sounds->setProperty("muted", false);
        QTRY_VERIFY(last("volume", from) > 0);
        QMetaObject::invokeMethod(sounds.data(), "endSlide");
    }

    // Petal has no "pull": its own light tick follows the hand instead, the
    // ticks nearer each other toward the notch, and none once it is over.
    void aThemeWithoutASlideTicks()
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { theme: Theme { source: \"file://" THEMES_DIR "/petal\" } }",
                          QUrl(QStringLiteral("file:///petal.qml")));
        QScopedPointer<QObject> sounds(component.create());
        QVERIFY2(sounds, qPrintable(component.errorString()));
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        const auto ticksFrom = [&](double from, double to) {
            const qsizetype before = played.size();
            for (int i = 1; i <= 20; ++i) { // no move passes two ticks at once
                slide(sounds.data(), from + (to - from) * i / 20);
                QTest::qWait(40); // slower than the ticks' own pace
            }
            return played.size() - before;
        };
        const qsizetype early = ticksFrom(0, 0.5), late = ticksFrom(0.5, 1);
        QCOMPARE(early, 4);
        QCOMPARE(late, 10);
        for (const QList<QVariant> &one : std::as_const(played)) {
            QCOMPARE(one.at(0).toString(), QStringLiteral("tick"));
            QCOMPARE(one.at(1).toUrl().fileName(), QStringLiteral("muted-pluck.wav"));
        }
        QMetaObject::invokeMethod(sounds.data(), "endSlide");
        QTest::qWait(60);
        QCOMPARE(played.size(), early + late);
    }
};

QTEST_MAIN(FeedbackBackendTest)
#include "feedback_backend_test.moc"
