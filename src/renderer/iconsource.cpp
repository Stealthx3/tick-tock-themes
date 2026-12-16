// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "iconsource.h"
#include "themesettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

namespace
{
/// tt- key to freedesktop and Breeze names, tried in order.
const struct {
    const char *key;
    const char *names;
} candidates[] = {
    {"addwidget", "list-add widget-new"},
    {"apps", "applications-all view-app-grid applications-other"},
    {"archive", "archive-insert package-x-generic"},
    {"ask", "help-about dialog-question"},
    {"audio", "audio-volume-high audio-card"},
    {"back", "go-previous"},
    {"batlow", "battery-020 battery-low"},
    {"battery", "battery-080 battery-good battery"},
    {"bell", "notifications preferences-desktop-notification"},
    {"bluetooth", "network-bluetooth preferences-system-bluetooth bluetooth"},
    {"bluetooth-connected", "network-bluetooth-activated preferences-system-bluetooth-activated network-bluetooth"},
    {"bluetooth-off", "network-bluetooth-inactive preferences-system-bluetooth-inactive"},
    {"browser", "internet-web-browser applications-internet"},
    {"brush", "draw-brush"},
    {"calendar", "view-calendar office-calendar"},
    {"call", "call-start"},
    {"camera", "camera-photo camera-web"},
    {"cast", "video-television network-wireless"},
    {"charging", "battery-080-charging battery-good-charging"},
    {"close", "window-close"},
    {"closer", "zoom-in"},
    {"cloud", "folder-cloud weather-clouds"},
    {"cluster", "view-group window-duplicate"},
    {"color", "color-picker preferences-desktop-color"},
    {"comment", "edit-comment"},
    // The context pie: the overflow mark Ember draws (a ☰ read as the app
    // menu, live walk LW-45).
    {"context", "overflow-menu view-more-symbolic application-menu"},
    {"controls", "configure preferences-system"},
    {"copy", "edit-copy"},
    {"curve", "draw-bezier-curves"},
    {"define", "accessories-dictionary help-contents"},
    {"delete", "edit-delete user-trash"},
    {"desktop", "user-desktop"},
    {"dnd", "notifications-disabled"},
    {"documents", "folder-documents x-office-document"},
    {"downloads", "folder-download download"},
    {"eraser", "draw-eraser"},
    {"exit", "application-exit system-log-out"},
    {"expose", "view-grid view-list-icons"},
    {"extract", "archive-extract"},
    {"favorite", "bookmarks emblem-favorite rating"},
    {"files", "system-file-manager folder"},
    {"fill", "fill-color"},
    {"folderpick", "folder-open"},
    {"followme", "window-pin find-location"},
    {"forward", "go-next mail-forward"},
    {"friends", "system-users"},
    {"fullscreen", "view-fullscreen"},
    {"gamepad", "input-gamepad applications-games"},
    {"headphones", "audio-headphones audio-headset"},
    {"here", "find-location mark-location"},
    {"highlight", "draw-highlight"},
    {"home", "go-home user-home"},
    {"hotspot", "network-wireless-hotspot"},
    {"info", "documentinfo help-about"},
    {"key", "dialog-password password-show-on"},
    {"keyboard", "input-keyboard"},
    {"lap", "chronometer-lap chronometer"},
    {"lasso", "edit-select-lasso select-lasso"},
    {"lock", "system-lock-screen object-locked"},
    {"lyrics", "view-media-lyrics view-list-text"},
    {"mail", "internet-mail mail-message"},
    {"maps", "find-location applications-geography"},
    {"maximize", "window-maximize"},
    {"messages", "dialog-messages mail-message"},
    {"mic", "audio-input-microphone"},
    {"minimize", "window-minimize"},
    {"miniplayer", "window-duplicate view-picture-in-picture"},
    {"movegroup", "transform-move object-group"},
    {"moveto", "transform-move go-jump"},
    {"copyto", "edit-copy folder-copy"},
    // Home's Music slot opens the player, not a folder (live walk LW-45).
    {"music", "media-playback-start applications-multimedia audio-x-generic"},
    {"mute", "audio-volume-muted"},
    {"newwindow", "window-new"},
    {"next", "media-skip-forward"},
    {"nextdesk", "go-next virtual-desktops"},
    {"prevdesk", "go-previous virtual-desktops"},
    {"notes", "knotes note text-x-generic"},
    {"off", "system-shutdown"},
    {"offline", "network-disconnect network-offline"},
    {"open", "document-open"},
    {"openwith", "document-open system-run"},
    {"overlayonly", "window-keep-above"},
    {"overview", "view-grid view-list-icons"},
    {"passthrough", "transform-browse edit-select"},
    {"pause", "media-playback-pause"},
    {"pencil", "draw-freehand document-edit"},
    {"phone", "smartphone phone"},
    {"picture", "image-x-generic viewimage"},
    {"pictures", "folder-pictures folder-image"},
    {"pin", "window-pin pin"},
    {"pinboard", "window-pin view-pim-notes"},
    {"play", "media-playback-start"},
    {"power", "system-shutdown"},
    {"previous", "media-skip-backward"},
    {"pushaway", "go-down window-keep-below"},
    {"queue", "view-media-playlist media-playlist-append"},
    {"quit", "application-exit"},
    {"react", "face-smile smiley"},
    {"readaloud", "text-speak audio-volume-high"},
    {"recent", "document-open-recent"},
    {"recenter", "zoom-fit-best transform-move"},
    {"record", "media-record"},
    {"rename", "edit-rename"},
    {"reply", "mail-reply-sender"},
    {"resize", "transform-scale"},
    {"ret", "edit-undo go-previous"},
    {"rotate", "object-rotate-right"},
    {"rotatelock", "rotation-locked-portrait object-rotate-right"},
    {"save", "document-save"},
    {"saver", "power-profile-power-saver-symbolic battery-profile-powersave battery"},
    {"balanced", "power-profile-balanced-symbolic battery-profile-balanced battery"},
    {"performance", "power-profile-performance-symbolic battery-profile-performance battery"},
    {"screenshot", "spectacle camera-photo"},
    {"search", "search edit-find"},
    {"settings", "configure preferences-system"},
    {"share", "document-share emblem-shared"},
    {"shareclip", "edit-paste klipper"},
    {"shuffle", "media-playlist-shuffle"},
    {"sidebyside", "view-split-left-right"},
    {"size12", "draw-freehand"},
    {"size2", "draw-freehand"},
    {"size24", "draw-freehand"},
    {"size48", "draw-freehand"},
    {"size6", "draw-freehand"},
    {"skip", "media-seek-forward"},
    {"snapleft", "view-left-new view-left-close go-first"},
    {"snapright", "view-right-new view-right-close go-last"},
    {"stop", "media-playback-stop"},
    {"subtitles", "add-subtitle media-view-subtitles-symbolic"},
    {"sun", "brightness-high weather-clear"},
    {"table", "view-table table"},
    {"tablet", "input-tablet tablet"},
    {"ticktock", "preferences-system-time clock"},
    {"timer", "chronometer player-time"},
    {"torch", "flashlight-on im-jabber"},
    {"translate", "crow-translate preferences-desktop-locale"},
    {"tray", "go-up arrow-up"},
    {"tv", "video-television"},
    {"ungroup", "object-ungroup"},
    {"uninstall", "edit-delete uninstall"},
    {"videos", "folder-videos video-x-generic"},
    {"voice", "audio-input-microphone"},
    {"volume", "audio-volume-medium audio-volume-high"},
    {"vpn", "network-vpn"},
    {"wallet", "wallet-open kwalletmanager"},
    {"watch", "smartwatch clock"},
    {"water", "raindrop weather-showers"},
    {"weather", "weather-few-clouds"},
    {"web", "internet-web-browser globe"},
    {"widgetactions", "overflow-menu view-more-symbolic"},
    {"more", "overflow-menu view-more-symbolic view-more-horizontal-symbolic"},
    {"widgets", "widget-alternatives"},
    {"wifi", "network-wireless"},
    {"wired", "network-wired network-wired-activated"},
    {"windows", "window-duplicate preferences-system-windows"},
    {"workout", "applications-healthcare face-cool"},
    {"xr", "video-display preferences-desktop-display"},
};
} // namespace

IconSource::IconSource(QObject *parent)
    : QObject(parent)
    , m_settings(new ThemeSettings(this))
{
    connect(m_settings, &ThemeSettings::changed, this, [this] {
        setSource(m_settings->source());
        if (m_settings->appIcons() != m_appIcons) {
            m_appIcons = m_settings->appIcons();
            Q_EMIT changed();
        }
    });
    setSource(m_settings->source());
    m_appIcons = m_settings->appIcons();
}

IconSource *IconSource::instance()
{
    static IconSource *source = new IconSource(QCoreApplication::instance());
    return source;
}

QString IconSource::resolve(const QString &name) const
{
    if (!m_plasma || !name.startsWith(QLatin1String("tt-")))
        return name;
    const QString key = name.mid(3);
    for (const auto &row : candidates) {
        if (key != QLatin1String(row.key))
            continue;
        const QStringList names = QString::fromLatin1(row.names).split(QLatin1Char(' '));
        for (const QString &candidate : names) {
            if (QIcon::hasThemeIcon(candidate))
                return candidate;
        }
    }
    return name;
}

void IconSource::setSource(const QString &source)
{
    const bool plasma = source == QLatin1String("plasma");
    if (plasma == m_plasma)
        return;
    m_plasma = plasma;
    Q_EMIT changed();
}

namespace
{
/// Every folder icon themes are installed in.
QStringList iconFolders()
{
    QStringList folders = QIcon::themeSearchPaths();
    folders += QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, QStringLiteral("icons"), QStandardPaths::LocateDirectory);
    folders.removeDuplicates();
    return folders;
}

/// The Icon= of a desktop file.
QString iconOf(const QString &desktopFile)
{
    QFile file(desktopFile);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    bool entry = false;
    while (!file.atEnd()) {
        const QByteArray line = file.readLine().trimmed();
        if (line.startsWith('[')) {
            if (entry)
                break;
            entry = line == "[Desktop Entry]";
        } else if (entry && line.startsWith("Icon=")) {
            return QString::fromUtf8(line.mid(5)).trimmed();
        }
    }
    return {};
}
} // namespace

void IconSource::setAppTheme(const QString &iconTheme)
{
    if (iconTheme == m_appTheme)
        return;
    m_appTheme = iconTheme;
    m_glyphs.clear();
    m_paths.clear();
    m_pathsStale = QDeadlineTimer();
    if (!iconTheme.isEmpty()) {
        const QStringList folders = iconFolders();
        for (const QString &folder : folders) {
            const QString apps = folder + QLatin1Char('/') + iconTheme + QStringLiteral("/apps/scalable/");
            if (QFileInfo(apps).isDir()) {
                m_glyphs = apps;
                break;
            }
        }
    }
    Q_EMIT changed();
}

QString IconSource::glyphFile(const QString &name) const
{
    if (m_glyphs.isEmpty() || name.isEmpty() || name.contains(QLatin1Char('/')))
        return {};
    const QString file = m_glyphs + name + QStringLiteral(".svg");
    return QFile::exists(file) ? file : QString();
}

QString IconSource::appGlyph(const QString &name, const QString &app) const
{
    if (!m_appIcons || m_plasma || m_glyphs.isEmpty())
        return {};
    if (!app.isEmpty()) {
        const QString stem = app.endsWith(QLatin1String(".desktop")) ? app.chopped(8) : app;
        // An id that is also a common icon name is there as <id>.desktop only.
        for (const QString &id : QStringList{stem + QStringLiteral(".desktop"), stem}) {
            if (const QString file = glyphFile(id); !file.isEmpty())
                return file;
        }
    }
    const bool url = name.startsWith(QLatin1String("file:"));
    if (url || name.startsWith(QLatin1Char('/')))
        return glyphFile(nameForPath(url ? QUrl(name).toLocalFile() : name));
    return glyphFile(name);
}

/// The icon name for an app whose desktop file names a picture by its path, as
/// snaps and AppImages do; empty for any other picture.
QString IconSource::nameForPath(const QString &path) const
{
    auto found = m_paths.constFind(path);
    if (found == m_paths.cend() && m_pathsStale.hasExpired()) {
        // Read once, and again at most once a minute, for an app installed since.
        m_pathsStale = QDeadlineTimer(60000);
        m_paths.clear();
        const QStringList glyphs = QDir(m_glyphs).entryList({QStringLiteral("*.svg")}, QDir::Files);
        for (const QString &glyph : glyphs) {
            const QString name = glyph.chopped(4);
            const QString id = name.endsWith(QLatin1String(".desktop")) ? name : name + QStringLiteral(".desktop");
            const QStringList entries = QStandardPaths::locateAll(QStandardPaths::ApplicationsLocation, id);
            for (const QString &entry : entries) {
                if (const QString icon = iconOf(entry); icon.startsWith(QLatin1Char('/')))
                    m_paths.insert(icon, name);
            }
        }
        found = m_paths.constFind(path);
    }
    if (found != m_paths.cend())
        return *found;
    // A snap's own picture, or a system one, whose desktop file has another id.
    const QStringList parts = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (parts.size() > 2 && parts.at(0) == QLatin1String("snap"))
        return parts.at(1);
    if (path.startsWith(QLatin1String("/usr/")) || path.startsWith(QLatin1String("/opt/")) || path.contains(QLatin1String("/flatpak/exports/share/icons/")))
        return QFileInfo(path).completeBaseName();
    return {};
}

QString IconSource::ownIcon(const QString &name) const
{
    if (m_appIcons || m_plasma || QIcon::themeName() != m_appTheme || glyphFile(name).isEmpty())
        return {};
    const QStringList folders = iconFolders();
    QStringList themes;
    for (const QString &folder : folders) {
        const QString index = folder + QLatin1Char('/') + m_appTheme + QStringLiteral("/index.theme");
        if (QFile::exists(index))
            themes = QSettings(index, QSettings::IniFormat).value(QStringLiteral("Icon Theme/Inherits")).toStringList();
    }
    if (!themes.contains(QLatin1String("hicolor")))
        themes << QStringLiteral("hicolor");
    for (const QString &theme : std::as_const(themes)) {
        QString best;
        int bestSize = -1;
        for (const QString &folder : folders) {
            const QString base = folder + QLatin1Char('/') + theme + QLatin1Char('/');
            if (!QFile::exists(base + QStringLiteral("index.theme")) && theme != QLatin1String("hicolor"))
                continue;
            // hicolor's index.theme is in one folder; its icons are in all.
            static QHash<QString, QHash<QString, int>> appFolders; // theme -> its app folders and their sizes
            if (!appFolders.contains(theme) && QFile::exists(base + QStringLiteral("index.theme"))) {
                const QSettings index(base + QStringLiteral("index.theme"), QSettings::IniFormat);
                QHash<QString, int> dirs;
                const QStringList listed = index.value(QStringLiteral("Icon Theme/Directories")).toStringList();
                for (const QString &dir : listed) {
                    if (index.value(dir + QStringLiteral("/Context")).toString() == QLatin1String("Applications"))
                        dirs.insert(dir, index.value(dir + QStringLiteral("/Size")).toInt() * index.value(dir + QStringLiteral("/Scale"), 1).toInt());
                }
                appFolders.insert(theme, dirs);
            }
            const QHash<QString, int> dirs = appFolders.value(theme);
            for (auto it = dirs.begin(); it != dirs.end(); ++it) {
                for (const char *suffix : {".svg", ".svgz", ".png"}) {
                    // A drawing wins over any picture; then the largest.
                    const int size = it.value() + (qstrcmp(suffix, ".png") == 0 ? 0 : 100000);
                    const QString file = base + it.key() + QLatin1Char('/') + name + QLatin1String(suffix);
                    if (size > bestSize && QFile::exists(file)) {
                        best = file;
                        bestSize = size;
                    }
                }
            }
        }
        if (!best.isEmpty())
            return best;
    }
    for (const char *suffix : {".svg", ".png", ".xpm"}) {
        const QString file = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("pixmaps/") + name + QLatin1String(suffix));
        if (!file.isEmpty())
            return file;
    }
    return {};
}

#include "moc_iconsource.cpp"
