// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "appicons.h"

#include "defaultapps.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

namespace
{
/// Every folder icon themes are installed in, the person's first.
QStringList iconFolders()
{
    QStringList folders = QStandardPaths::locateAll(QStandardPaths::GenericDataLocation, QStringLiteral("icons"), QStandardPaths::LocateDirectory);
    folders += QIcon::themeSearchPaths();
    folders.removeDuplicates();
    return folders;
}

/// Names that stand for a kind and are also what some app calls its own icon
/// (Konsole, Dolphin): the kind's drawing only for the default app.
bool isSharedName(const QString &name)
{
    return name == QLatin1String("utilities-terminal") || name == QLatin1String("system-file-manager");
}
/// Names for a kind alone: the kind's drawing, unless it is said whose icon it is.
bool isKindName(const QString &name)
{
    return name == QLatin1String("internet-web-browser") || name == QLatin1String("internet-mail");
}
} // namespace

AppIcons::AppIcons(QObject *parent)
    : QObject(parent)
{
}

void AppIcons::forget()
{
    m_found.clear();
    m_paths.clear();
    m_pathsStale = QDeadlineTimer();
}

QString AppIcons::theme() const
{
    return m_theme;
}

void AppIcons::setTheme(const QString &iconTheme)
{
    if (iconTheme == m_theme)
        return;
    m_theme = iconTheme;
    m_folders.clear();
    forget();
    if (!iconTheme.isEmpty()) {
        const QStringList folders = iconFolders();
        for (const QString &folder : folders) {
            const QString theme = folder + QLatin1Char('/') + iconTheme + QLatin1Char('/');
            if (QFileInfo(theme).isDir())
                m_folders << theme;
        }
    }
    Q_EMIT changed();
}

QString AppIcons::drawing(const QString &name) const
{
    if (name.isEmpty() || name.contains(QLatin1Char('/')))
        return {};
    for (const QString &folder : m_folders) {
        for (const char *suffix : {".svg", ".png"}) {
            const QString file = folder + QStringLiteral("apps/scalable/") + name + QLatin1String(suffix);
            if (QFile::exists(file))
                return file;
        }
    }
    return {};
}

QString AppIcons::glyph(const QString &name, const QString &app) const
{
    if (m_folders.isEmpty() || (name.isEmpty() && app.isEmpty()) || name.startsWith(QLatin1String("tt-")))
        return {};
    const QString key = name + QLatin1Char('\n') + app;
    if (const auto found = m_found.constFind(key); found != m_found.cend())
        return *found;
    const auto look = [&]() -> QString {
        const QString id = app.endsWith(QLatin1String(".desktop")) ? app.chopped(8) : app;
        // An app's own drawing. An id that is also a common icon name is there
        // as <id>.desktop only.
        const auto own = [this](const QString &of) {
            const QString file = of.isEmpty() ? QString() : drawing(of + QStringLiteral(".desktop"));
            return file.isEmpty() ? drawing(of) : file;
        };
        if (const QString file = own(id); !file.isEmpty())
            return file;
        const bool url = name.startsWith(QLatin1String("file:"));
        const bool isPath = url || name.startsWith(QLatin1Char('/'));
        const QString path = !isPath ? QString() : url ? QUrl(name).toLocalFile() : name;
        if (!isSharedName(name) && !(isKindName(name) && !app.isEmpty())) {
            if (const QString file = drawing(isPath ? nameForPath(path) : name); !file.isEmpty())
                return file;
        }
        // A kind's, for the default app of the kind.
        if (!m_defaults) {
            m_defaults = new DefaultApps(const_cast<AppIcons *>(this));
            connect(m_defaults, &DefaultApps::changed, this, [this] {
                const_cast<AppIcons *>(this)->forget();
                Q_EMIT const_cast<AppIcons *>(this)->changed();
            });
        }
        for (const DefaultApps::Kind &kind : DefaultApps::kinds()) {
            const DefaultApps::App standard = m_defaults->of(kind.key);
            if (standard.id.isEmpty())
                continue;
            const bool same = !id.isEmpty() ? id == standard.id : (name == standard.id || (isPath ? path : name) == standard.icon);
            if (!same)
                continue;
            if (const QString file = own(standard.id); !file.isEmpty())
                return file;
            for (const QString &folder : m_folders) {
                if (const QString file = folder + QStringLiteral("kinds/") + kind.key + QStringLiteral(".svg"); QFile::exists(file))
                    return file;
            }
        }
        return {};
    };
    const QString file = look();
    m_found.insert(key, file);
    return file;
}

bool AppIcons::followsColor(const QString &file)
{
    QFile svg(file);
    if (!file.endsWith(QLatin1String(".svg")) || !svg.open(QIODevice::ReadOnly))
        return false;
    const QByteArray text = svg.readAll();
    return text.contains("ColorScheme-Text") || text.contains("currentColor");
}

/// The icon name for an app whose desktop file names a picture by its path, as
/// snaps and AppImages do; empty for any other picture.
QString AppIcons::nameForPath(const QString &path) const
{
    auto found = m_paths.constFind(path);
    if (found == m_paths.cend() && m_pathsStale.hasExpired()) {
        // Read once, and again at most once a minute, for an app installed since.
        m_pathsStale = QDeadlineTimer(60000);
        m_paths.clear();
        QStringList glyphs;
        for (const QString &folder : m_folders)
            glyphs += QDir(folder + QStringLiteral("apps/scalable")).entryList({QStringLiteral("*.svg"), QStringLiteral("*.png")}, QDir::Files);
        for (const QString &glyph : std::as_const(glyphs)) {
            const QString name = glyph.chopped(4);
            const QString id = name.endsWith(QLatin1String(".desktop")) ? name : name + QStringLiteral(".desktop");
            const QStringList entries = QStandardPaths::locateAll(QStandardPaths::ApplicationsLocation, id);
            for (const QString &entry : entries) {
                if (const QString icon = DefaultApps::iconOf(entry); icon.startsWith(QLatin1Char('/')))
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

QString AppIcons::ownIcon(const QString &name) const
{
    if (m_theme.isEmpty() || QIcon::themeName() != m_theme || drawing(name).isEmpty())
        return {};
    const QStringList folders = iconFolders();
    QStringList themes;
    for (const QString &folder : folders) {
        const QString index = folder + QLatin1Char('/') + m_theme + QStringLiteral("/index.theme");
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

#include "moc_appicons.cpp"
