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
#include <QFile>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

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
        QVERIFY(sounds && call);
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

        g->setProperty("fullscreen", true);
        QVERIFY(sounds->property("silent").toBool());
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

QTEST_MAIN(FeedbackSoundsTest)
#include "feedback_sounds_test.moc"
