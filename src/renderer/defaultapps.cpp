// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "defaultapps.h"

#include "rcfilewatch.h"

#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <functional>

namespace
{
/// Calls `entry` with each group, key and value of an INI-like file. Keys lose
/// their [locale] or [$flags].
void readEntries(const QString &path, const std::function<void(const QByteArray &, const QByteArray &, const QString &)> &entry)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    QByteArray group;
    while (!file.atEnd()) {
        const QByteArray line = file.readLine().trimmed();
        if (line.startsWith('[') && line.endsWith(']')) {
            group = line.mid(1, line.size() - 2);
        } else if (const qsizetype equals = line.indexOf('='); equals > 0 && !line.startsWith('#')) {
            QByteArray key = line.left(equals).trimmed();
            if (const qsizetype bracket = key.indexOf('['); bracket > 0)
                key.truncate(bracket);
            entry(group, key, QString::fromUtf8(line.mid(equals + 1)).trimmed());
        }
    }
}

QString stem(const QString &id)
{
    return id.endsWith(QLatin1String(".desktop")) ? id.chopped(8) : id;
}
} // namespace

const QList<DefaultApps::Kind> &DefaultApps::kinds()
{
    const auto of = [](const char *key, const char *handles) {
        return Kind{QString::fromLatin1(key), QString::fromLatin1(handles).split(QLatin1Char(' '), Qt::SkipEmptyParts)};
    };
    // The types Plasma's Default Applications page sets, where it has the kind.
    static const QList<Kind> all{
        of("browser", "x-scheme-handler/https x-scheme-handler/http text/html"),
        of("mail", "x-scheme-handler/mailto"),
        of("calendar", "text/calendar"),
        of("maps", "x-scheme-handler/geo"),
        of("filemanager", "inode/directory"),
        of("terminal", ""),
        of("texteditor", "text/plain"),
        of("music", "audio/mpeg audio/flac"),
        of("video", "video/mp4 video/x-matroska"),
        of("pictures", "image/png image/jpeg"),
        of("documents", "application/pdf"),
        of("archives", "application/zip application/x-tar"),
        of("torrents", "application/x-bittorrent x-scheme-handler/magnet"),
    };
    return all;
}

DefaultApps::DefaultApps(QObject *parent)
    : QObject(parent)
{
    // The files a person's choice is written to. The system's own lists, read
    // too, change with packages only.
    for (const char *file : {"mimeapps.list", "kde-mimeapps.list", "kdeglobals"})
        connect(new ticktock::themes::RcFileWatch(QString::fromLatin1(file), this), &ticktock::themes::RcFileWatch::changed, this, &DefaultApps::read);
    read();
}

DefaultApps::App DefaultApps::of(const QString &kind) const
{
    return m_apps.value(kind);
}

QString DefaultApps::desktopFile(const QString &id)
{
    if (id.isEmpty() || id.contains(QLatin1Char('/')))
        return {};
    QString name = stem(id) + QStringLiteral(".desktop");
    QString file = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, name);
    // "kde-foo.desktop" may be kde/foo.desktop.
    for (qsizetype dash = name.indexOf(QLatin1Char('-')); file.isEmpty() && dash >= 0; dash = name.indexOf(QLatin1Char('-'), dash + 1)) {
        QString inFolder = name;
        inFolder[dash] = QLatin1Char('/');
        file = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, inFolder);
    }
    return file;
}

QString DefaultApps::iconOf(const QString &desktopFile)
{
    QString icon;
    readEntries(desktopFile, [&icon](const QByteArray &group, const QByteArray &key, const QString &value) {
        if (icon.isEmpty() && group == "Desktop Entry" && key == "Icon")
            icon = value;
    });
    return icon;
}

void DefaultApps::read()
{
    // Every mimeapps.list in the order the specification gives: the person's,
    // the system's configuration, then the applications folders; in each, the
    // desktop's own before the common one.
    QStringList names;
    const QStringList desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower().split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &desktop : desktops)
        names << desktop + QStringLiteral("-mimeapps.list");
    names << QStringLiteral("mimeapps.list");
    QHash<QString, QStringList> handlers;
    const QStringList folders = QStandardPaths::standardLocations(QStandardPaths::GenericConfigLocation) + QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &folder : folders) {
        for (const QString &name : std::as_const(names)) {
            readEntries(folder + QLatin1Char('/') + name, [&handlers](const QByteArray &group, const QByteArray &key, const QString &value) {
                if (group == "Default Applications")
                    handlers[QString::fromUtf8(key)] += value.split(QLatin1Char(';'), Qt::SkipEmptyParts);
            });
        }
    }
    // The terminal, as KTerminalLauncherJob reads it: Konsole where nothing is set.
    QString service, application;
    const QStringList configs = QStandardPaths::locateAll(QStandardPaths::GenericConfigLocation, QStringLiteral("kdeglobals"));
    for (const QString &config : configs) {
        readEntries(config, [&](const QByteArray &group, const QByteArray &key, const QString &value) {
            if (group == "General" && key == "TerminalService" && service.isEmpty())
                service = value;
            else if (group == "General" && key == "TerminalApplication" && application.isEmpty())
                application = QFileInfo(value.section(QLatin1Char(' '), 0, 0)).fileName();
        });
    }
    QStringList terminals{service};
    if (service.isEmpty())
        terminals = application.isEmpty() ? QStringList{QStringLiteral("org.kde.konsole")} : QStringList{application, QStringLiteral("org.kde.") + application};

    QHash<QString, App> apps;
    for (const Kind &kind : kinds()) {
        QStringList ids = kind.handles.isEmpty() ? terminals : QStringList();
        for (const QString &type : kind.handles)
            ids += handlers.value(type);
        for (const QString &id : std::as_const(ids)) {
            if (const QString file = desktopFile(id); !file.isEmpty()) {
                apps.insert(kind.key, {stem(id), iconOf(file)});
                break;
            }
        }
    }
    if (apps == m_apps)
        return;
    m_apps = apps;
    Q_EMIT changed();
}

#include "moc_defaultapps.cpp"
