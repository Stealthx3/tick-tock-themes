// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "gtkthemefollower.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

namespace ticktock::themes
{

namespace
{
const QString kScheme = QString::fromLatin1(GtkThemeFollower::colorScheme);
const QString kTheme = QString::fromLatin1(GtkThemeFollower::gtkTheme);
// What a GTK theme of "" (never set) means on Plasma: kde-gtk-config's own default.
const QString kPlasmaDefault = QStringLiteral("Breeze");

QString gtk4ConfigDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/gtk-4.0");
}

QByteArray importLine()
{
    return QByteArrayLiteral("@import '") + GtkThemeFollower::libadwaitaFile + QByteArrayLiteral("';");
}

QString currentColorScheme()
{
    KSharedConfig::Ptr globals = KSharedConfig::openConfig(QStringLiteral("kdeglobals"), KConfig::NoGlobals);
    globals->reparseConfiguration();
    return globals->group(QStringLiteral("General")).readEntry("ColorScheme", QStringLiteral("BreezeLight"));
}

QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool writeAll(const QString &path, const QByteArray &contents)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(contents) == contents.size();
}
} // namespace

GtkThemeFollower::GtkThemeFollower(GtkConfigClient &client, const QString &libadwaitaSource)
    : m_client(client)
    , m_libadwaitaSource(libadwaitaSource)
{
    if (m_libadwaitaSource.isEmpty())
        m_libadwaitaSource = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                    QStringLiteral("themes/%1/libadwaita/colors.css").arg(kTheme));
}

GtkFollowChange GtkThemeFollower::sync()
{
    KSharedConfig::Ptr stateConfig = KSharedConfig::openStateConfig(QStringLiteral("ticktockstaterc"));
    stateConfig->reparseConfiguration();
    KConfigGroup state = stateConfig->group(QStringLiteral("GtkTheme"));
    const QString scheme = currentColorScheme();
    const QString lastSeen = state.readEntry("Scheme", QString());
    const QString applied = state.readEntry("Applied", QString());

    if (scheme == kScheme) {
        if (lastSeen == scheme) {
            // This choice was handled: keep libadwaita's copy as installed
            // (a package update may change it), and nothing else.
            if (QFile::exists(gtk4ConfigDir() + QLatin1Char('/') + QLatin1String(libadwaitaFile)))
                installLibadwaita();
            return GtkFollowChange::Kept;
        }
        if (!m_client.available())
            return GtkFollowChange::Waiting;
        const QString current = m_client.gtkTheme();
        if (current != kTheme) {
            m_client.setGtkTheme(kTheme);
            state.writeEntry("Applied", kTheme);
            state.writeEntry("Replaced", current.isEmpty() ? kPlasmaDefault : current);
        }
        installLibadwaita();
        state.writeEntry("Scheme", scheme);
        stateConfig->sync();
        return GtkFollowChange::Applied;
    }

    if (lastSeen == scheme && applied.isEmpty())
        return GtkFollowChange::None;
    GtkFollowChange change = GtkFollowChange::None;
    if (!applied.isEmpty()) {
        if (!m_client.available())
            return GtkFollowChange::Waiting;
        if (m_client.gtkTheme() == kTheme) {
            m_client.setGtkTheme(state.readEntry("Replaced", kPlasmaDefault));
            change = GtkFollowChange::Restored;
        } else {
            change = GtkFollowChange::LeftAlone;
        }
        state.deleteEntry("Applied");
        state.deleteEntry("Replaced");
    }
    // libadwaita's colors go with the scheme, whatever the GTK theme.
    removeLibadwaita();
    state.writeEntry("Scheme", scheme);
    stateConfig->sync();
    return change;
}

void GtkThemeFollower::installLibadwaita()
{
    const QByteArray colors = readAll(m_libadwaitaSource);
    if (colors.isEmpty())
        return;
    const QString dir = gtk4ConfigDir();
    QDir().mkpath(dir);
    const QString copy = dir + QLatin1Char('/') + QLatin1String(libadwaitaFile);
    if (readAll(copy) != colors)
        writeAll(copy, colors);
    // Beside kde-gtk-config's own imports, which it keeps when it rewrites the file.
    const QString gtkCss = dir + QStringLiteral("/gtk.css");
    QByteArray css = readAll(gtkCss);
    if (!css.contains(importLine())) {
        if (!css.isEmpty() && !css.endsWith('\n'))
            css += '\n';
        writeAll(gtkCss, css + importLine() + '\n');
    }
}

void GtkThemeFollower::removeLibadwaita()
{
    const QString dir = gtk4ConfigDir();
    QFile::remove(dir + QLatin1Char('/') + QLatin1String(libadwaitaFile));
    const QString gtkCss = dir + QStringLiteral("/gtk.css");
    QByteArray css = readAll(gtkCss);
    if (!css.contains(importLine()))
        return;
    QList<QByteArray> lines = css.split('\n');
    lines.removeIf([](const QByteArray &line) {
        return line.trimmed() == importLine();
    });
    writeAll(gtkCss, lines.join('\n'));
}

} // namespace ticktock::themes
