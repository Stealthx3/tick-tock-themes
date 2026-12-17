// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "soundgate.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QHash>
#include <QJSEngine>
#include <QPointer>

namespace
{
const QString NotificationsService = QStringLiteral("org.ticktock.Notifications");
const QString NotificationsPath = QStringLiteral("/Notifications");
const QString MprisPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
const QString MprisPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString MprisPlayer = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString Properties = QStringLiteral("org.freedesktop.DBus.Properties");
const QString TimepieceService = QStringLiteral("org.ticktock.Timepiece");
const QString TimepiecePath = QStringLiteral("/Timepiece");
} // namespace

// Follows the session bus for the gate: Do not disturb, MPRIS players and the
// Timepiece behind a fullscreen app.
class SoundGateBus : public QObject
{
    Q_OBJECT
public:
    explicit SoundGateBus(SoundGate *gate)
        : QObject(gate)
        , m_gate(gate)
        , m_bus(QDBusConnection::sessionBus())
    {
        if (!m_bus.isConnected())
            return;
        // Do not disturb: read when the service appears, then follow its signal.
        auto *watcher = new QDBusServiceWatcher(NotificationsService, m_bus,
                                                QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this);
        connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, &SoundGateBus::readDoNotDisturb);
        connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
            m_gate->setDoNotDisturb(false);
        });
        m_bus.connect(NotificationsService, NotificationsPath, NotificationsService, QStringLiteral("DoNotDisturbChanged"), this,
                      SLOT(onDoNotDisturbChanged(bool)));
        readDoNotDisturb();

        // Fullscreen: the Timepiece's Presence, read when it appears and
        // followed after that; gone, nothing is behind a fullscreen app.
        auto *timepiece = new QDBusServiceWatcher(TimepieceService, m_bus,
                                                  QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this);
        connect(timepiece, &QDBusServiceWatcher::serviceRegistered, this, &SoundGateBus::readPresence);
        connect(timepiece, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
            m_gate->setFullscreen(false);
        });
        m_bus.connect(TimepieceService, TimepiecePath, Properties, QStringLiteral("PropertiesChanged"), this,
                      SLOT(onTimepieceChanged(QDBusMessage)));
        readPresence();

        // MPRIS: every player's PlaybackStatus, keyed by its unique bus name
        // (signals come from that name, not the well-known one).
        m_bus.connect(QString(), MprisPath, Properties, QStringLiteral("PropertiesChanged"), this, SLOT(onPropertiesChanged(QDBusMessage)));
        m_bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"), QStringLiteral("org.freedesktop.DBus"),
                      QStringLiteral("NameOwnerChanged"), this, SLOT(onNameOwnerChanged(QString, QString, QString)));
        auto *names = new QDBusPendingCallWatcher(m_bus.interface()->asyncCall(QStringLiteral("ListNames")), this);
        connect(names, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QStringList> reply = *call;
            if (reply.isError())
                return;
            for (const QString &name : reply.value()) {
                if (name.startsWith(MprisPrefix))
                    readPlayer(name);
            }
        });
    }

private Q_SLOTS:
    void onDoNotDisturbChanged(bool on)
    {
        m_gate->setDoNotDisturb(on);
    }

    void onTimepieceChanged(const QDBusMessage &message)
    {
        const QList<QVariant> args = message.arguments();
        if (args.size() < 2 || args.at(0).toString() != TimepieceService)
            return;
        const QVariantMap changed = qdbus_cast<QVariantMap>(args.at(1));
        if (changed.contains(QStringLiteral("Presence")))
            m_gate->setFullscreen(changed.value(QStringLiteral("Presence")).toString() == QLatin1String("behind"));
    }

    void onPropertiesChanged(const QDBusMessage &message)
    {
        const QList<QVariant> args = message.arguments();
        if (args.size() < 2 || args.at(0).toString() != MprisPlayer)
            return;
        const QVariantMap changed = qdbus_cast<QVariantMap>(args.at(1));
        if (changed.contains(QStringLiteral("PlaybackStatus")))
            setPlaying(message.service(), changed.value(QStringLiteral("PlaybackStatus")).toString() == QLatin1String("Playing"));
    }

    void onNameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner)
    {
        if (!name.startsWith(MprisPrefix))
            return;
        if (!oldOwner.isEmpty())
            setPlaying(oldOwner, false, true);
        if (!newOwner.isEmpty())
            readPlayer(name);
    }

private:
    void readDoNotDisturb()
    {
        QDBusMessage get = QDBusMessage::createMethodCall(NotificationsService, NotificationsPath, Properties, QStringLiteral("Get"));
        get << NotificationsService << QStringLiteral("DoNotDisturb");
        auto *call = new QDBusPendingCallWatcher(m_bus.asyncCall(get), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QDBusVariant> reply = *call;
            // Nobody there to ask: what the host set meanwhile stands. (When
            // the service leaves, the watcher above ends Do not disturb.)
            if (!reply.isError())
                m_gate->setDoNotDisturb(reply.value().variant().toBool());
        });
    }

    void readPresence()
    {
        QDBusMessage get = QDBusMessage::createMethodCall(TimepieceService, TimepiecePath, Properties, QStringLiteral("Get"));
        get << TimepieceService << QStringLiteral("Presence");
        auto *call = new QDBusPendingCallWatcher(m_bus.asyncCall(get), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QDBusVariant> reply = *call;
            if (!reply.isError())
                m_gate->setFullscreen(reply.value().variant().toString() == QLatin1String("behind"));
        });
    }

    void readPlayer(const QString &name)
    {
        QDBusMessage get = QDBusMessage::createMethodCall(name, MprisPath, Properties, QStringLiteral("Get"));
        get << MprisPlayer << QStringLiteral("PlaybackStatus");
        auto *owner = new QDBusPendingCallWatcher(m_bus.interface()->asyncCall(QStringLiteral("GetNameOwner"), name), this);
        connect(owner, &QDBusPendingCallWatcher::finished, this, [this, get](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QString> unique = *call;
            if (unique.isError())
                return;
            const QString id = unique.value();
            auto *status = new QDBusPendingCallWatcher(m_bus.asyncCall(get), this);
            connect(status, &QDBusPendingCallWatcher::finished, this, [this, id](QDBusPendingCallWatcher *call) {
                call->deleteLater();
                const QDBusPendingReply<QDBusVariant> reply = *call;
                if (!reply.isError())
                    setPlaying(id, reply.value().variant().toString() == QLatin1String("Playing"));
            });
        });
    }

    void setPlaying(const QString &player, bool playing, bool gone = false)
    {
        if (gone)
            m_playing.remove(player);
        else
            m_playing.insert(player, playing);
        bool any = false;
        for (bool p : std::as_const(m_playing))
            any = any || p;
        m_gate->setMediaPlaying(any);
    }

    SoundGate *m_gate;
    QDBusConnection m_bus;
    QHash<QString, bool> m_playing;
};

struct SoundGate::Private {
    bool fullscreen = false;
    bool doNotDisturb = false;
    bool mediaPlaying = false;
};

SoundGate::SoundGate(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    new SoundGateBus(this);
}

SoundGate::~SoundGate() = default;

SoundGate *SoundGate::instance()
{
    static QPointer<SoundGate> gate;
    if (!gate)
        gate = new SoundGate;
    return gate;
}

SoundGate *SoundGate::create(QQmlEngine *, QJSEngine *)
{
    SoundGate *gate = instance();
    QJSEngine::setObjectOwnership(gate, QJSEngine::CppOwnership);
    return gate;
}

bool SoundGate::fullscreen() const
{
    return d->fullscreen;
}

void SoundGate::setFullscreen(bool on)
{
    if (on != d->fullscreen) {
        d->fullscreen = on;
        Q_EMIT changed();
    }
}

bool SoundGate::doNotDisturb() const
{
    return d->doNotDisturb;
}

void SoundGate::setDoNotDisturb(bool on)
{
    if (on != d->doNotDisturb) {
        d->doNotDisturb = on;
        Q_EMIT changed();
    }
}

bool SoundGate::mediaPlaying() const
{
    return d->mediaPlaying;
}

void SoundGate::setMediaPlaying(bool on)
{
    if (on != d->mediaPlaying) {
        d->mediaPlaying = on;
        Q_EMIT changed();
    }
}

bool SoundGate::silent() const
{
    return d->fullscreen || d->doNotDisturb;
}

qreal SoundGate::factor() const
{
    if (silent())
        return 0;
    return d->mediaPlaying ? DuckLevel : 1;
}

#include "soundgate.moc"
#include "moc_soundgate.cpp"
