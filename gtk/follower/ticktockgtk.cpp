// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The kded module that runs the GTK theme follower (gtkthemefollower.h) in
// every Plasma session, Tick-Tock's or not: at start, when kdeglobals' color
// scheme changes, and when kde-gtk-config's service appears. It also takes
// Ember's fonts away when another global theme is chosen (emberfonts.h), and
// gives GTK the general font at its exact size after kde-gtk-config has
// rounded it (gtkfontsize.h).

// GIO first: Qt's `signals` keyword is a field name in its headers.
#pragma push_macro("signals")
#undef signals
#include <gio/gio.h>
#pragma pop_macro("signals")

#include "emberfonts.h"
#include "gtkfontsize.h"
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

// gsettings' org.gnome.desktop.interface, where kde-gtk-config writes GTK's
// font for Wayland apps. Nothing when the schema is not installed (GSettings
// would abort on a missing one).
class GioFontSettings : public ticktock::themes::GtkFontSettings
{
public:
    GioFontSettings()
    {
        GSettingsSchemaSource *source = g_settings_schema_source_get_default();
        GSettingsSchema *schema = source ? g_settings_schema_source_lookup(source, "org.gnome.desktop.interface", TRUE) : nullptr;
        if (!schema)
            return;
        for (const char *key : {"font-name", "document-font-name"})
            if (g_settings_schema_has_key(schema, key))
                m_keys << QString::fromLatin1(key);
        g_settings_schema_unref(schema);
        m_settings = g_settings_new("org.gnome.desktop.interface");
    }
    ~GioFontSettings() override
    {
        if (m_settings)
            g_object_unref(m_settings);
    }
    QString value(const QString &key) const override
    {
        if (!m_settings || !m_keys.contains(key))
            return {};
        gchar *value = g_settings_get_string(m_settings, key.toUtf8().constData());
        const QString result = QString::fromUtf8(value);
        g_free(value);
        return result;
    }
    void setValue(const QString &key, const QString &value) override
    {
        if (!m_settings || !m_keys.contains(key))
            return;
        g_settings_set_string(m_settings, key.toUtf8().constData(), value.toUtf8().constData());
        g_settings_sync();
    }
    GSettings *settings() const
    {
        return m_settings;
    }

private:
    GSettings *m_settings = nullptr;
    QStringList m_keys;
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
        , m_fontSize(&m_gsettings)
    {
        connect(m_globals.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group, const QByteArrayList &names) {
            if (group.name() == QLatin1String("General") && names.contains(QByteArrayLiteral("ColorScheme")))
                sync();
            if (group.name() == QLatin1String("KDE") && names.contains(QByteArrayLiteral("LookAndFeelPackage")))
                syncFonts();
            if (group.name() == QLatin1String("General") && names.contains(QByteArrayLiteral("font")))
                m_fontTimer.start();
        });
        connect(&m_service, &QDBusServiceWatcher::serviceRegistered, this, &TickTockGtkModule::sync);
        connect(&m_service, &QDBusServiceWatcher::serviceRegistered, &m_fontTimer, qOverload<>(&QTimer::start));
        // GTK's font size: once kde-gtk-config has written the font (it does
        // when it starts and when the font changes, in this same process), and
        // whenever gsettings' font changes.
        m_fontTimer.setSingleShot(true);
        m_fontTimer.setInterval(1500);
        connect(&m_fontTimer, &QTimer::timeout, this, &TickTockGtkModule::syncFontSize);
        if (m_gsettings.settings())
            g_signal_connect(m_gsettings.settings(), "changed", G_CALLBACK(&TickTockGtkModule::gsettingsChanged), this);
        // After the other modules of this phase, kde-gtk-config's among them.
        QTimer::singleShot(0, this, &TickTockGtkModule::sync);
        QTimer::singleShot(0, this, &TickTockGtkModule::syncFonts);
        m_fontTimer.start();
    }

    ~TickTockGtkModule() override
    {
        if (m_gsettings.settings())
            g_signal_handlers_disconnect_by_data(m_gsettings.settings(), this);
    }

private:
    static void gsettingsChanged(GSettings *, const gchar *key, gpointer self)
    {
        if (qstrcmp(key, "font-name") == 0 || qstrcmp(key, "document-font-name") == 0)
            static_cast<TickTockGtkModule *>(self)->m_fontTimer.start();
    }

    void syncFontSize()
    {
        const QStringList changed = m_fontSize.sync();
        if (!changed.isEmpty())
            qCInfo(TICKTOCK_GTK) << "GTK apps get the font at its exact size, which kde-gtk-config rounded:" << changed;
    }

    // Leaving Ember: its fonts out of the defaults. Choosing it: Plasma writes
    // its fonts as defaults but tells nobody when the person had no font of
    // their own (it reverts a key that is not there), so kde-gtk-config never
    // passes Inter to GTK. Either way, the news goes to whoever follows
    // kdeglobals and to Qt apps, as Plasma's global theme page sends it; for
    // a choice, once Plasma has finished writing.
    void syncFonts()
    {
        switch (ticktock::themes::EmberFonts::syncKonsole()) {
        case ticktock::themes::EmberFonts::KonsoleChange::Set:
            qCInfo(TICKTOCK_GTK) << "Konsole's default profile is Ember's (IBM Plex Mono)";
            break;
        case ticktock::themes::EmberFonts::KonsoleChange::Removed:
            qCInfo(TICKTOCK_GTK) << "Ember is no longer the global theme: Konsole's default profile is its own again";
            break;
        default:
            break;
        }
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
        // kde-gtk-config writes the font again on the news.
        m_fontTimer.start();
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
    GioFontSettings m_gsettings;
    ticktock::themes::GtkFontSize m_fontSize;
    QTimer m_fontTimer;
};

K_PLUGIN_CLASS_WITH_JSON(TickTockGtkModule, "ticktockgtk.json")

#include "ticktockgtk.moc"
