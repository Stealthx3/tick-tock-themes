// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The kded module that runs the GTK theme follower (gtkthemefollower.h) in
// every Plasma session, Tick-Tock's or not: at start, when kdeglobals' color
// scheme changes, and when kde-gtk-config's service appears.

#include "gtkthemefollower.h"

#include <KConfigWatcher>
#include <KDEDModule>
#include <KPluginFactory>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QLoggingCategory>
#include <QTimer>

Q_LOGGING_CATEGORY(TICKTOCK_GTK, "org.ticktock.gtk", QtInfoMsg)

namespace
{
const QString kService = QStringLiteral("org.kde.GtkConfig");

// kde-gtk-config's kded module. It lives in this same kded, so Qt delivers
// these calls to it directly, without a round trip through the bus.
class DBusGtkConfig : public ticktock::themes::GtkConfigClient
{
public:
    bool available() const override
    {
        return QDBusConnection::sessionBus().interface()->isServiceRegistered(kService);
    }
    QString gtkTheme() const override
    {
        const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(method(QStringLiteral("gtkTheme")));
        return reply.isValid() ? reply.value() : QString();
    }
    void setGtkTheme(const QString &name) override
    {
        QDBusMessage call = method(QStringLiteral("setGtkTheme"));
        call << name;
        const QDBusMessage reply = QDBusConnection::sessionBus().call(call);
        if (reply.type() == QDBusMessage::ErrorMessage)
            qCWarning(TICKTOCK_GTK) << "kde-gtk-config did not set the GTK theme" << name << reply.errorMessage();
    }

private:
    static QDBusMessage method(const QString &name)
    {
        return QDBusMessage::createMethodCall(kService, QStringLiteral("/GtkConfig"), QStringLiteral("org.kde.GtkConfig"), name);
    }
};
} // namespace

class TickTockGtkModule : public KDEDModule
{
    Q_OBJECT
public:
    TickTockGtkModule(QObject *parent, const QVariantList &)
        : KDEDModule(parent)
        , m_follower(m_client)
        , m_globals(KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("kdeglobals"), KConfig::NoGlobals)))
        , m_service(kService, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForRegistration)
    {
        connect(m_globals.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group, const QByteArrayList &names) {
            if (group.name() == QLatin1String("General") && names.contains(QByteArrayLiteral("ColorScheme")))
                sync();
        });
        connect(&m_service, &QDBusServiceWatcher::serviceRegistered, this, &TickTockGtkModule::sync);
        // After the other modules of this phase, kde-gtk-config's among them.
        QTimer::singleShot(0, this, &TickTockGtkModule::sync);
    }

private:
    void sync()
    {
        using ticktock::themes::GtkFollowChange;
        switch (m_follower.sync()) {
        case GtkFollowChange::Applied:
            qCInfo(TICKTOCK_GTK) << "TickTockEmber is the color scheme: GTK apps follow it";
            break;
        case GtkFollowChange::Restored:
            qCInfo(TICKTOCK_GTK) << "the color scheme is no longer TickTockEmber: the GTK theme it replaced is back";
            break;
        case GtkFollowChange::Waiting:
            qCInfo(TICKTOCK_GTK) << "waiting for kde-gtk-config to set the GTK theme";
            break;
        default:
            break;
        }
    }

    DBusGtkConfig m_client;
    ticktock::themes::GtkThemeFollower m_follower;
    KConfigWatcher::Ptr m_globals;
    QDBusServiceWatcher m_service;
};

K_PLUGIN_CLASS_WITH_JSON(TickTockGtkModule, "ticktockgtk.json")

#include "ticktockgtk.moc"
