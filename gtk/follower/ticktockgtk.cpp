// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The kded module that runs the GTK theme follower (gtkthemefollower.h) in
// every Plasma session, Tick-Tock's or not: at start, when kdeglobals' color
// scheme changes, and when kde-gtk-config's service appears. It also takes
// Ember's fonts away when another global theme is chosen (emberfonts.h).

#include "emberfonts.h"
#include "gtkthemefollower.h"

#include <KConfigWatcher>
#include <KDEDModule>
#include <KPluginFactory>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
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
            if (group.name() == QLatin1String("KDE") && names.contains(QByteArrayLiteral("LookAndFeelPackage")))
                syncFonts();
        });
        connect(&m_service, &QDBusServiceWatcher::serviceRegistered, this, &TickTockGtkModule::sync);
        // After the other modules of this phase, kde-gtk-config's among them.
        QTimer::singleShot(0, this, &TickTockGtkModule::sync);
        QTimer::singleShot(0, this, &TickTockGtkModule::syncFonts);
    }

private:
    // Leaving Ember: its fonts out of the defaults. Choosing it: Plasma writes
    // its fonts as defaults but tells nobody when the person had no font of
    // their own (it reverts a key that is not there), so kde-gtk-config never
    // passes Inter to GTK. Either way, the news goes to whoever follows
    // kdeglobals and to Qt apps, as Plasma's global theme page sends it; for
    // a choice, once Plasma has finished writing.
    void syncFonts()
    {
        const QHash<QString, QStringList> removed = m_fonts.sync();
        if (!removed.isEmpty()) {
            qCInfo(TICKTOCK_GTK) << "Ember is no longer the global theme: its fonts are taken out of the defaults" << removed;
            announceFonts(removed);
        } else if (ticktock::themes::EmberFonts::emberChosen()) {
            QTimer::singleShot(1000, this, [this] {
                if (ticktock::themes::EmberFonts::emberChosen())
                    announceFonts(ticktock::themes::EmberFonts::fontKeys());
            });
        }
    }

    void announceFonts(const QHash<QString, QStringList> &keys)
    {
        using Changes = QHash<QString, QByteArrayList>;
        qDBusRegisterMetaType<Changes>();
        Changes changes;
        for (auto it = keys.cbegin(); it != keys.cend(); ++it)
            for (const QString &key : it.value())
                changes[it.key()] << key.toUtf8();
        QDBusMessage changed = QDBusMessage::createSignal(QStringLiteral("/kdeglobals"), QStringLiteral("org.kde.kconfig.notify"), QStringLiteral("ConfigChanged"));
        changed.setArguments({QVariant::fromValue(changes)});
        QDBusConnection::sessionBus().send(changed);
        QDBusConnection::sessionBus().send(
            QDBusMessage::createSignal(QStringLiteral("/KDEPlatformTheme"), QStringLiteral("org.kde.KDEPlatformTheme"), QStringLiteral("refreshFonts")));
    }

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
    ticktock::themes::EmberFonts m_fonts;
    KConfigWatcher::Ptr m_globals;
    QDBusServiceWatcher m_service;
};

K_PLUGIN_CLASS_WITH_JSON(TickTockGtkModule, "ticktockgtk.json")

#include "ticktockgtk.moc"
