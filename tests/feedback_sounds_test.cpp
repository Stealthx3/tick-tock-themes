// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// FeedbackSounds and the gate around it (artbook rule 1.18): Do not disturb
// and a fullscreen app silence it, playing media ducks it, a burst of one
// event sounds once, a missing output is tried once, and ThemeSettings reads
// the Ambiance volume for the Table. The session bus parts run on a private
// bus (dbus-run-session, from CTest) and are skipped without one.

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QLoggingCategory>
#include <QProcess>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QTimer>

#include <atomic>
#include <cmath>

namespace
{
// tick-tock-notifications' Do not disturb, as the gate reads it.
class FakeNotifications : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.ticktock.Notifications")
    Q_PROPERTY(bool DoNotDisturb READ doNotDisturb)
public:
    bool on = false;
    bool doNotDisturb() const
    {
        return on;
    }
Q_SIGNALS:
    void DoNotDisturbChanged(bool on);
};

// The Timepiece's Presence, as the gate reads it ("behind": a fullscreen app).
class FakeTimepiece : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.ticktock.Timepiece")
    Q_PROPERTY(QString Presence READ presence)
public:
    QString now = QStringLiteral("placed");
    QString presence() const
    {
        return now;
    }
};

// An MPRIS player's Player interface.
class FakePlayer : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
public:
    QString status = QStringLiteral("Stopped");
    QString playbackStatus() const
    {
        return status;
    }
};

QtMessageHandler previousHandler = nullptr;
int soundEffectWarnings = 0;
void countWarnings(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (type == QtWarningMsg && message.contains(QLatin1String("QSoundEffect")))
        ++soundEffectWarnings;
    previousHandler(type, context, message);
}

// Qt 6.8 and 6.9 say "decoder ready" on their loading thread while it holds the
// sample's lock and is about to take the cache's. Holding it there makes a
// request for that file on the main thread hang every time, not one in many.
// Qt 6.10 and later never say it.
std::atomic<int> decodes = 0;
void slowDecoder(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (qstrcmp(context.category, "qt.multimedia.samplecache") == 0) {
        if (message.startsWith(QLatin1String("QSample: decoder ready"))) {
            ++decodes;
            QThread::msleep(3);
        }
        return;
    }
    previousHandler(type, context, message);
}
} // namespace

class FeedbackSoundsTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;
    QQmlEngine *m_engine = nullptr;

    QObject *gate()
    {
        return m_engine->singletonInstance<QObject *>("org.ticktock.themes", "SoundGate");
    }

    QObject *createSounds(const QByteArray &extra = {})
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { theme: ActiveTheme.theme\n" + extra + "}",
                          QUrl(QStringLiteral("file:///sounds.qml")));
        QObject *sounds = component.create();
        if (!sounds)
            qWarning() << component.errors();
        return sounds;
    }

    // Plays `event` once (after its gap) and returns the played() arguments.
    QVariantList playOnce(QObject *sounds, const QString &event)
    {
        QTest::qWait(FeedbackGapMs + 10);
        QSignalSpy played(sounds, SIGNAL(played(QString, QUrl, qreal, bool)));
        bool ok = false;
        QMetaObject::invokeMethod(sounds, "play", Q_RETURN_ARG(bool, ok), Q_ARG(QString, event));
        return ok && played.size() == 1 ? played.at(0) : QVariantList{};
    }

    static constexpr int FeedbackGapMs = 150; // FeedbackSounds::EventGapMs

    // Runs leaveWhileLoading() below; false when it does not end.
    bool leaves(const QString &theme, int ms)
    {
        QProcess process;
        process.setProcessChannelMode(QProcess::ForwardedChannels);
        process.start(QCoreApplication::applicationFilePath(), {QStringLiteral("--leave-while-loading"), theme, QString::number(ms)});
        if (process.waitForFinished(8000))
            return process.exitCode() == 0;
        process.kill();
        process.waitForFinished();
        return false;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        // The QSoundEffect path, whatever backend is installed here
        // (feedback_backend_test covers the backend path).
        qputenv("TICKTOCK_SOUND_BACKEND", "qt");
        m_engine = new QQmlEngine(this);
        m_engine->addImportPath(QStringLiteral(QML_IMPORT_DIR));
    }

    // Do not disturb and a fullscreen app silence every gated FeedbackSounds;
    // a host that opts out (a call) still sounds.
    void theGateSilences()
    {
        QObject *g = gate();
        QVERIFY(g);
        QScopedPointer<QObject> sounds(createSounds());
        QScopedPointer<QObject> call(createSounds("gated: false\n"));
        QScopedPointer<QObject> ringing(createSounds("overFullscreen: true\n"));
        QVERIFY(sounds && call && ringing);
        QVERIFY(!sounds->property("silent").toBool());

        g->setProperty("doNotDisturb", true);
        QVERIFY(g->property("silent").toBool());
        QVERIFY(sounds->property("silent").toBool());
        QVERIFY(!call->property("silent").toBool());
        const QVariantList dnd = playOnce(sounds.data(), QStringLiteral("open"));
        QCOMPARE(dnd.size(), 4);
        QCOMPARE(dnd.at(3).toBool(), false); // reported, not audible
        g->setProperty("doNotDisturb", false);
        QVERIFY(!sounds->property("silent").toBool());

        // An incoming call sounds over a fullscreen app (maintainer,
        // 2026-12-17), never in Do not disturb.
        g->setProperty("doNotDisturb", true);
        QVERIFY(ringing->property("silent").toBool());
        g->setProperty("doNotDisturb", false);
        QVERIFY(!ringing->property("silent").toBool());

        g->setProperty("fullscreen", true);
        QVERIFY(sounds->property("silent").toBool());
        QVERIFY(!ringing->property("silent").toBool());
        QCOMPARE(playOnce(sounds.data(), QStringLiteral("open")).value(3).toBool(), false);
        QVERIFY(playOnce(ringing.data(), QStringLiteral("notificationArrive")).value(2).toReal() > 0);
        g->setProperty("fullscreen", false);
        QVERIFY(!sounds->property("silent").toBool());

        sounds->setProperty("muted", true);
        QVERIFY(sounds->property("silent").toBool());
    }

    // Playing media ducks feedback to DuckLevel.
    void playingMediaDucks()
    {
        QObject *g = gate();
        QScopedPointer<QObject> sounds(createSounds());
        const qreal full = playOnce(sounds.data(), QStringLiteral("select")).value(2).toReal();
        QVERIFY(full > 0);
        g->setProperty("mediaPlaying", true);
        QCOMPARE(g->property("factor").toReal(), 0.5);
        const qreal ducked = playOnce(sounds.data(), QStringLiteral("select")).value(2).toReal();
        g->setProperty("mediaPlaying", false);
        QVERIFY(std::abs(ducked - full * 0.5) < 1e-6);
    }

    // The gate follows tick-tock-notifications' Do not disturb and MPRIS
    // players on the session bus.
    void theGateFollowsTheSessionBus()
    {
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("no session bus (run under dbus-run-session)");
        QObject *g = gate();
        QDBusConnection other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("fakes"));
        QVERIFY(other.isConnected());
        auto restore = qScopeGuard([&] {
            other.unregisterService(QStringLiteral("org.ticktock.Notifications"));
            other.unregisterService(QStringLiteral("org.mpris.MediaPlayer2.fake"));
            QDBusConnection::disconnectFromBus(QStringLiteral("fakes"));
        });

        FakeNotifications notifications;
        notifications.on = true;
        QVERIFY(other.registerObject(QStringLiteral("/Notifications"), &notifications,
                                     QDBusConnection::ExportAllProperties | QDBusConnection::ExportAllSignals));
        QVERIFY(other.registerService(QStringLiteral("org.ticktock.Notifications")));
        QTRY_VERIFY(g->property("doNotDisturb").toBool()); // read when the service appears
        notifications.on = false;
        Q_EMIT notifications.DoNotDisturbChanged(false);
        QTRY_VERIFY(!g->property("doNotDisturb").toBool()); // followed by its signal
        notifications.on = true;
        Q_EMIT notifications.DoNotDisturbChanged(true);
        QTRY_VERIFY(g->property("doNotDisturb").toBool());
        other.unregisterService(QStringLiteral("org.ticktock.Notifications"));
        QTRY_VERIFY(!g->property("doNotDisturb").toBool()); // gone: not in Do not disturb

        FakePlayer player;
        player.status = QStringLiteral("Playing");
        QVERIFY(other.registerObject(QStringLiteral("/org/mpris/MediaPlayer2"), &player, QDBusConnection::ExportAllProperties));
        QVERIFY(other.registerService(QStringLiteral("org.mpris.MediaPlayer2.fake")));
        QTRY_VERIFY(g->property("mediaPlaying").toBool());
        player.status = QStringLiteral("Paused");
        QDBusMessage changed = QDBusMessage::createSignal(QStringLiteral("/org/mpris/MediaPlayer2"),
                                                          QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"));
        changed << QStringLiteral("org.mpris.MediaPlayer2.Player") << QVariantMap{{QStringLiteral("PlaybackStatus"), player.status}} << QStringList();
        QVERIFY(other.send(changed));
        QTRY_VERIFY(!g->property("mediaPlaying").toBool());
        player.status = QStringLiteral("Playing");
        QDBusMessage again = QDBusMessage::createSignal(QStringLiteral("/org/mpris/MediaPlayer2"),
                                                        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"));
        again << QStringLiteral("org.mpris.MediaPlayer2.Player") << QVariantMap{{QStringLiteral("PlaybackStatus"), player.status}} << QStringList();
        QVERIFY(other.send(again));
        QTRY_VERIFY(g->property("mediaPlaying").toBool());
        other.unregisterService(QStringLiteral("org.mpris.MediaPlayer2.fake"));
        QTRY_VERIFY(!g->property("mediaPlaying").toBool()); // the player left
    }

    // Fullscreen follows the Timepiece: its Presence "behind" is a
    // fullscreen app on top (rule 4.20), read when it appears, followed by
    // PropertiesChanged, and over when it leaves.
    void theGateFollowsTheTimepiece()
    {
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("no session bus (run under dbus-run-session)");
        QObject *g = gate();
        g->setProperty("fullscreen", false);
        QDBusConnection other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("timepiece"));
        QVERIFY(other.isConnected());
        auto restore = qScopeGuard([&] {
            other.unregisterService(QStringLiteral("org.ticktock.Timepiece"));
            QDBusConnection::disconnectFromBus(QStringLiteral("timepiece"));
        });
        const auto announce = [&](const QString &presence) {
            QDBusMessage changed = QDBusMessage::createSignal(QStringLiteral("/Timepiece"), QStringLiteral("org.freedesktop.DBus.Properties"),
                                                              QStringLiteral("PropertiesChanged"));
            changed << QStringLiteral("org.ticktock.Timepiece") << QVariantMap{{QStringLiteral("Presence"), presence}} << QStringList();
            return other.send(changed);
        };

        FakeTimepiece timepiece;
        timepiece.now = QStringLiteral("behind");
        QVERIFY(other.registerObject(QStringLiteral("/Timepiece"), &timepiece, QDBusConnection::ExportAllProperties));
        QVERIFY(other.registerService(QStringLiteral("org.ticktock.Timepiece")));
        QTRY_VERIFY(g->property("fullscreen").toBool()); // read when it appears
        QVERIFY(g->property("silent").toBool());
        timepiece.now = QStringLiteral("bead"); // folded for a maximized window: not fullscreen
        QVERIFY(announce(timepiece.now));
        QTRY_VERIFY(!g->property("fullscreen").toBool());
        timepiece.now = QStringLiteral("behind");
        QVERIFY(announce(timepiece.now));
        QTRY_VERIFY(g->property("fullscreen").toBool());
        other.unregisterService(QStringLiteral("org.ticktock.Timepiece"));
        QTRY_VERIFY(!g->property("fullscreen").toBool()); // gone: nothing to be behind
    }

    // Ticks that come quickly are a little quieter (maintainer, 2026-12-17):
    // 1.5 dB each time the pause halves below 150 ms; a slow one is as loud
    // as before.
    void fastTicksAreQuieter()
    {
        QScopedPointer<QObject> sounds(createSounds());
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        const auto tick = [&](int after) {
            QTest::qWait(after);
            const int before = played.size();
            QMetaObject::invokeMethod(sounds.data(), "tick", Q_ARG(QString, QString()));
            return played.size() > before ? played.last().at(2).toReal() : -1.0;
        };
        const qreal slow = tick(200);
        QVERIFY(slow > 0);
        QCOMPARE(tick(200), slow);
        // 40 ms after the last (more on a slow machine): about 2.9 dB softer.
        const qreal fast = tick(40);
        QVERIFY(fast > 0);
        QVERIFY2(fast < slow * 0.9 && fast > slow * 0.6, qPrintable(QStringLiteral("%1 against %2").arg(fast).arg(slow)));
        // At most 28 ms apart is the most it gets: about 3.6 dB.
        QVERIFY(tick(30) >= slow * std::pow(10.0, -3.7 / 20));
        QCOMPARE(tick(200), slow);
    }

    // Five arrivals in one step sound once (tick-tock-notifications NT-05);
    // after the gap the event sounds again.
    void aBurstSoundsOnce()
    {
        QScopedPointer<QObject> sounds(createSounds());
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        QTest::qWait(FeedbackGapMs + 10);
        for (int i = 0; i < 5; ++i)
            QMetaObject::invokeMethod(sounds.data(), "play", Q_ARG(QString, QStringLiteral("notificationArrive")));
        QCOMPARE(played.size(), 1);
        QMetaObject::invokeMethod(sounds.data(), "play", Q_ARG(QString, QStringLiteral("select")));
        QCOMPARE(played.size(), 2); // another event is not held back
        QTest::qWait(FeedbackGapMs + 10);
        QMetaObject::invokeMethod(sounds.data(), "play", Q_ARG(QString, QStringLiteral("notificationArrive")));
        QCOMPARE(played.size(), 3);
    }

    // A dial turned quickly: each step sounds, not one in four (the wheel over
    // the Timepiece's volume, 2026-12-16). Steps that come all at once are one.
    void aDialsStepsAllSound()
    {
        QScopedPointer<QObject> sounds(createSounds());
        QSignalSpy played(sounds.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        const auto step = [&] {
            QMetaObject::invokeMethod(sounds.data(), "play", Q_ARG(QString, QStringLiteral("detent")));
        };
        for (int i = 0; i < 6; ++i) {
            step();
            QTest::qWait(50); // never less than that, however slow the machine
        }
        QCOMPARE(played.size(), 6);
        QElapsedTimer burst;
        burst.start();
        for (int i = 0; i < 5; ++i)
            step();
        if (burst.elapsed() < 28) // FeedbackSounds::TickIntervalMs; else the machine was too slow to call it one
            QCOMPARE(played.size(), 7);
    }

    // Nothing asks Qt for a file that is still being decoded (sampleloader.h):
    // not the second voice, not a theme change, not a second player in the
    // process. Before 2026-12-15 this hung in Qt 6.8; a failure here is the
    // test's time limit.
    void loadingNeverHangs()
    {
        QQmlComponent component(m_engine);
        component.setData("import QtQuick\nimport org.ticktock.themes\nItem { id: root\n"
                          "property Theme ember: Theme { source: \"ember\" }\n"
                          "property Theme petal: Theme { source: \"" THEMES_DIR "/petal\" }\n"
                          "property bool swapped: false\n"
                          "property alias first: one\n"
                          "FeedbackSounds { id: one; theme: root.swapped ? root.petal : root.ember }\n"
                          "FeedbackSounds { theme: root.swapped ? root.ember : root.petal }\n"
                          "FeedbackSounds { theme: root.petal }\n}",
                          QUrl(QStringLiteral("file:///players.qml")));
        decodes = 0;
        previousHandler = qInstallMessageHandler(slowDecoder);
        QLoggingCategory::setFilterRules(QStringLiteral("qt.multimedia.samplecache.debug=true"));
        auto restore = qScopeGuard([] {
            QLoggingCategory::setFilterRules(QString());
            qInstallMessageHandler(previousHandler);
        });
        for (int round = 0; round < 8; ++round) {
            QScopedPointer<QObject> players(component.create());
            QVERIFY2(players, qPrintable(component.errorString()));
            if (!players->property("first").value<QObject *>()->property("audioAvailable").toBool())
                QSKIP("built without Qt Multimedia: nothing loads");
            QCOMPARE(players->property("petal").value<QObject *>()->property("themeId").toString(), QStringLiteral("org.ticktock.petal"));
            QTest::qWait(round * 4); // the change comes at another point of the loading each time
            players->setProperty("swapped", true);
            QTest::qWait(round % 3 * 10);
            auto *first = players->property("first").value<QObject *>();
            QMetaObject::invokeMethod(first, "play", Q_ARG(QString, QStringLiteral("open")));
        }
        if (QLibraryInfo::version() < QVersionNumber(6, 10))
            QVERIFY(decodes > 0); // else the loop proved nothing
    }

    // Leaving while the sounds still load (a shell stopped right after it
    // started) ends the process. In one of its own: main() below.
    void leavingWhileLoadingEnds()
    {
        for (int ms : {0, 2, 5})
            QVERIFY2(leaves(QStringLiteral("ember"), ms), qPrintable(QStringLiteral("leaving at %1 ms").arg(ms)));
    }

    // A WAV that holds less than it says has failed, like one that cannot be
    // read: the theme warns, its event is silent, and neither a theme change
    // nor quitting waits for the rest of it (Qt 6.8 does, for ever).
    void aDamagedSoundFails_data()
    {
        QFile whole(QStringLiteral(THEMES_DIR "/petal/sounds/muted-pluck.wav"));
        QVERIFY(whole.open(QIODevice::ReadOnly));
        const QByteArray wav = whole.readAll();
        const qsizetype data = wav.indexOf("data");
        QVERIFY(data > 0);
        auto sized = [&](quint32 size, const QByteArray &samples) -> QByteArray {
            QByteArray out = wav.left(data + 4);
            out.append(reinterpret_cast<const char *>(&size), 4); // little endian, as every platform here
            return out + samples;
        };
        QTest::addColumn<QByteArray>("wav");
        QTest::newRow("half") << wav.left(wav.size() / 2);
        QTest::newRow("in the RIFF header") << wav.left(7);
        QTest::newRow("in the format") << wav.left(26);
        QTest::newRow("before the sound") << wav.left(data + 5);
        QTest::newRow("in a sample") << sized(1001, QByteArray(1002, '\0'));
        QTest::newRow("no sound") << sized(0, {});
        QTest::newRow("empty") << QByteArray();
    }
    void aDamagedSoundFails()
    {
        QFETCH(QByteArray, wav);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QDirIterator it(QStringLiteral(THEMES_DIR "/petal"), QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString from = it.next();
            const QString to = dir.path() + from.mid(int(qstrlen(THEMES_DIR "/petal")));
            QVERIFY(QDir().mkpath(QFileInfo(to).path()) && QFile::copy(from, to));
        }
        const QString damaged = dir.path() + QStringLiteral("/sounds/muted-pluck.wav");
        QVERIFY(QFile::remove(damaged));
        QFile file(damaged);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(wav);
        file.close();

        QQmlComponent component(m_engine);
        component.setData(QStringLiteral("import org.ticktock.themes\nTheme { source: \"%1\" }").arg(dir.path()).toUtf8(), QUrl(QStringLiteral("file:///damaged.qml")));
        QScopedPointer<QObject> theme(component.create());
        QVERIFY(theme);
        QCOMPARE(theme->property("themeId").toString(), QStringLiteral("org.ticktock.petal"));
        const QStringList warnings = theme->property("warnings").toStringList().filter(QStringLiteral("muted-pluck.wav"));
        QVERIFY(!warnings.isEmpty());
        // In a process of its own, as it could hang: it loads, then changes
        // theme, then leaves.
        QVERIFY(leaves(dir.path(), 100));
    }

    // A sound played while its file is still being decoded is not lost: it
    // sounds once it is.
    void aSoundPlayedWhileLoadingIsHeard()
    {
        QScopedPointer<QObject> sounds(createSounds());
        bool ok = false;
        QMetaObject::invokeMethod(sounds.data(), "play", Q_RETURN_ARG(bool, ok), Q_ARG(QString, QStringLiteral("open")));
        QVERIFY(ok);
        QSet<int> states; // QSoundEffect::Status
        bool heard = false;
        for (int i = 0; i < 100 && !heard; ++i) {
            const QObjectList children = sounds->children();
            for (const QObject *child : children) {
                if (!child->inherits("QSoundEffect"))
                    continue;
                states.insert(child->property("status").toInt());
                heard = heard || child->property("playing").toBool();
            }
            QTest::qWait(5);
        }
        if (!states.contains(2)) // Ready
            QSKIP("no audio output to play on");
        QVERIFY(heard);
    }

    // With no usable output, an event is tried once, not on every aim
    // (context pies F-18). On a machine with sound nothing warns at all.
    void aFailedOutputIsNotRetried()
    {
        QScopedPointer<QObject> sounds(createSounds());
        QTest::qWait(200); // the effects load
        soundEffectWarnings = 0;
        previousHandler = qInstallMessageHandler(countWarnings);
        auto restore = qScopeGuard([] {
            qInstallMessageHandler(previousHandler);
        });
        for (int i = 0; i < 6; ++i) {
            QTest::qWait(FeedbackGapMs + 10);
            QMetaObject::invokeMethod(sounds.data(), "play", Q_ARG(QString, QStringLiteral("open")));
        }
        QVERIFY2(soundEffectWarnings <= 1, qPrintable(QString::number(soundEffectWarnings)));
    }

    // A change written to ticktockrc with no notification (or whose
    // ConfigChanged is lost, as in one Table e2e run in two) still lands:
    // ThemeSettings follows the file too.
    void aChangeWithoutNotifyLands()
    {
        if (!HAVE_KCONFIG)
            QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
        QObject *settings = m_engine->singletonInstance<QObject *>("org.ticktock.themes", "ThemeSettings");
        QVERIFY(settings);
        auto write = [this](const QByteArray &text) {
            QFile rc(m_config.path() + QStringLiteral("/ticktockrc"));
            QVERIFY(rc.open(QIODevice::WriteOnly | QIODevice::Truncate));
            rc.write(text);
        };
        write("[Sound]\nAmbianceVolume=0.4\n");
        QTRY_COMPARE(settings->property("ambianceVolume").toReal(), 0.4);
        // Replaced, as a save does (a new file): still followed.
        QFile::remove(m_config.path() + QStringLiteral("/ticktockrc"));
        write("[Sound]\nAmbianceVolume=0.7\n");
        QTRY_COMPARE(settings->property("ambianceVolume").toReal(), 0.7);
        QFile::remove(m_config.path() + QStringLiteral("/ticktockrc"));
        QTRY_COMPARE(settings->property("ambianceVolume").toReal(), 1.0);
    }

    // The All sounds master over a volume per category (maintainer,
    // 2026-12-08): each event follows its category, or the player's own.
    void categoriesAndTheMaster()
    {
        if (!HAVE_KCONFIG)
            QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
        auto write = [this](const QByteArray &text) {
            QFile rc(m_config.path() + QStringLiteral("/ticktockrc"));
            QVERIFY(rc.open(QIODevice::WriteOnly | QIODevice::Truncate));
            rc.write(text);
        };
        auto restore = qScopeGuard([this] {
            QFile::remove(m_config.path() + QStringLiteral("/ticktockrc"));
        });
        QScopedPointer<QObject> plain(createSounds());
        const qreal openFull = playOnce(plain.data(), QStringLiteral("open")).value(2).toReal();
        const qreal detentFull = playOnce(plain.data(), QStringLiteral("detent")).value(2).toReal();
        QVERIFY(openFull > 0 && detentFull > 0);

        write("[Sound]\nControlsVolume=0\n");
        QScopedPointer<QObject> sounds(createSounds());
        QCOMPARE(playOnce(sounds.data(), QStringLiteral("detent")).value(2).toReal(), 0.0); // a control's sound
        QVERIFY(qAbs(playOnce(sounds.data(), QStringLiteral("open")).value(2).toReal() - openFull) < 1e-6); // a pie's is not
        // A player in the controls' category: its tick follows Controls.
        QScopedPointer<QObject> controls(createSounds("category: \"controls\"\n"));
        QCOMPARE(playOnce(controls.data(), QStringLiteral("tick")).value(2).toReal(), 0.0);
        // A per-call category beats the player's own: the controls play
        // through the pie look's shared "pies" player and pass "controls".
        QScopedPointer<QObject> pies(createSounds("category: \"pies\"\n"));
        QTest::qWait(FeedbackGapMs + 10);
        QSignalSpy perCall(pies.data(), SIGNAL(played(QString, QUrl, qreal, bool)));
        bool played = false;
        QMetaObject::invokeMethod(pies.data(), "tick", Q_RETURN_ARG(bool, played), Q_ARG(QString, QStringLiteral("controls")));
        QVERIFY(played);
        QCOMPARE(perCall.at(0).at(2).toReal(), 0.0);
        QTest::qWait(FeedbackGapMs + 10);
        QMetaObject::invokeMethod(pies.data(), "play", Q_RETURN_ARG(bool, played), Q_ARG(QString, QStringLiteral("detent")),
                                  Q_ARG(QString, QStringLiteral("pies")));
        QVERIFY(played && perCall.size() == 2);
        QVERIFY(perCall.at(1).at(2).toReal() > 0); // a detent played as a pie's sound follows Pies

        write("[Sound]\nAllSounds=0\n");
        QScopedPointer<QObject> muted(createSounds());
        QCOMPARE(playOnce(muted.data(), QStringLiteral("open")).value(2).toReal(), 0.0);
        QObject *settings = m_engine->singletonInstance<QObject *>("org.ticktock.themes", "ThemeSettings");
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(settings->property("allSounds").toReal(), 0.0); // for the Table's ambiance
        QCOMPARE(settings->property("categoryVolumes").toMap().value(QStringLiteral("pies")).toReal(), 1.0);
    }

    // [Sound] AmbianceVolume for the Table (tick-tock-table T-01).
    void theAmbianceVolumeIsRead()
    {
        if (!HAVE_KCONFIG)
            QSKIP("ThemeSettings reads ticktockrc with KConfig, not in this build");
        QObject *settings = m_engine->singletonInstance<QObject *>("org.ticktock.themes", "ThemeSettings");
        QVERIFY(settings);
        QCOMPARE(settings->property("ambianceVolume").toReal(), 1.0); // the default
        const QString dir = m_config.path();
        QFile rc(dir + QStringLiteral("/ticktockrc"));
        QVERIFY(rc.open(QIODevice::WriteOnly));
        rc.write("[Sound]\nAmbianceVolume=0.3\n");
        rc.close();
        QSignalSpy changed(settings, SIGNAL(soundChanged()));
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(changed.size(), 1);
        QCOMPARE(settings->property("ambianceVolume").toReal(), 0.3);
        QFile::remove(rc.fileName());
        QMetaObject::invokeMethod(settings, "reload");
        QCOMPARE(settings->property("ambianceVolume").toReal(), 1.0);
    }
};

namespace
{
// A player starts loading a theme's sounds; `ms` later it changes to Ember and
// the application quits.
int leaveWhileLoading(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral(QML_IMPORT_DIR));
    QQmlComponent component(&engine);
    component.setData(QStringLiteral("import QtQuick\nimport org.ticktock.themes\nFeedbackSounds { property bool change: false\n"
                                     "property Theme first: Theme { source: \"%1\" }\nproperty Theme ember: Theme { source: \"ember\" }\n"
                                     "theme: change ? ember : first }")
                          .arg(QString::fromLocal8Bit(argv[2]))
                          .toUtf8(),
                      QUrl(QStringLiteral("file:///sounds.qml")));
    QScopedPointer<QObject> sounds(component.create());
    if (!sounds)
        return 1;
    QTimer::singleShot(atoi(argv[3]), &app, [&] {
        sounds->setProperty("change", true);
        QCoreApplication::quit();
    });
    return app.exec();
}
} // namespace

int main(int argc, char **argv)
{
    if (argc == 4 && qstrcmp(argv[1], "--leave-while-loading") == 0)
        return leaveWhileLoading(argc, argv);
    QTEST_SET_MAIN_SOURCE_PATH
    QGuiApplication app(argc, argv);
    FeedbackSoundsTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "feedback_sounds_test.moc"
