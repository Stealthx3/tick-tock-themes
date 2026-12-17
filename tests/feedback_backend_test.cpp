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
};

QTEST_MAIN(FeedbackBackendTest)
#include "feedback_backend_test.moc"
