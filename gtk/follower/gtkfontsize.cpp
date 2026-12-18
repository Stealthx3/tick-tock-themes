// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "gtkfontsize.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#include <cmath>
#include <csignal>
#include <unistd.h>

namespace ticktock::themes
{

namespace
{
// The general font as kdeglobals gives it to kde-gtk-config (QFont::toString:
// "family,pointSize,pixelSize,..."). Read by hand: no QFont, so no QtGui.
bool generalFont(QString *family, double *pointSize)
{
    KSharedConfig::Ptr globals = KSharedConfig::openConfig(QStringLiteral("kdeglobals"));
    globals->reparseConfiguration();
    const QStringList fields = globals->group(QStringLiteral("General")).readEntry("font", QString()).split(QLatin1Char(','));
    if (fields.size() < 2)
        return false;
    bool ok = false;
    *family = fields.at(0).trimmed();
    *pointSize = fields.at(1).toDouble(&ok);
    return ok && !family->isEmpty() && *pointSize > 0;
}

QString configPath(const QString &name)
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QLatin1Char('/') + name;
}

// A line `<prefix>"<value>"` (GTK 2's gtkrc, xsettingsd's configuration).
bool fixQuotedLine(const QString &path, const QString &prefix, const QString &family, double pointSize)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    file.close();
    bool changed = false;
    for (QString &line : lines) {
        if (!line.startsWith(prefix))
            continue;
        const qsizetype open = line.indexOf(QLatin1Char('"'), prefix.size());
        const qsizetype close = line.lastIndexOf(QLatin1Char('"'));
        if (open < 0 || close <= open)
            continue;
        const QString exact = GtkFontSize::exact(line.mid(open + 1, close - open - 1), family, pointSize);
        if (!exact.isEmpty()) {
            line = line.left(open + 1) + exact + line.mid(close);
            changed = true;
        }
    }
    if (!changed)
        return false;
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    out.write(lines.join(QLatin1Char('\n')).toUtf8());
    return out.commit();
}

// xsettingsd rereads its configuration on SIGHUP, as when kde-gtk-config
// rewrites it. Only the person's own xsettingsd.
void reloadXSettingsd()
{
    const QDir proc(QStringLiteral("/proc"));
    for (const QString &pid : proc.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        bool number = false;
        const pid_t id = pid.toInt(&number);
        if (!number)
            continue;
        QFile comm(proc.filePath(pid + QStringLiteral("/comm")));
        if (!comm.open(QIODevice::ReadOnly) || comm.readAll().trimmed() != "xsettingsd")
            continue;
        if (QFileInfo(proc.filePath(pid)).ownerId() == getuid())
            ::kill(id, SIGHUP);
    }
}
} // namespace

GtkFontSize::GtkFontSize(GtkFontSettings *gsettings)
    : m_gsettings(gsettings)
{
}

QString GtkFontSize::exact(const QString &value, const QString &family, double pointSize)
{
    if (std::abs(pointSize - std::round(pointSize)) < 1e-6)
        return {};
    // QFont::pointSize() rounds as qRound does: 11.5 is 12.
    const QString rounded = QLatin1Char(' ') + QString::number(qRound(pointSize));
    if (!value.startsWith(family) || !value.endsWith(rounded))
        return {};
    return value.left(value.size() - rounded.size() + 1) + QString::number(pointSize);
}

QStringList GtkFontSize::sync()
{
    QStringList changed;
    QString family;
    double pointSize = 0;
    if (!generalFont(&family, &pointSize) || std::abs(pointSize - std::round(pointSize)) < 1e-6)
        return changed;

    // GTK 3 and 4: settings.ini, as kde-gtk-config writes it (KConfig).
    for (const QString &name : {QStringLiteral("gtk-3.0/settings.ini"), QStringLiteral("gtk-4.0/settings.ini")}) {
        const QString path = configPath(name);
        if (!QFile::exists(path))
            continue;
        KConfig ini(path, KConfig::SimpleConfig);
        KConfigGroup settings(&ini, QStringLiteral("Settings"));
        const QString exact = GtkFontSize::exact(settings.readEntry("gtk-font-name", QString()), family, pointSize);
        if (!exact.isEmpty()) {
            settings.writeEntry("gtk-font-name", exact);
            ini.sync();
            changed << name;
        }
    }

    // GTK 2, and X11 apps through xsettingsd.
    if (fixQuotedLine(QDir::homePath() + QStringLiteral("/.gtkrc-2.0"), QStringLiteral("gtk-font-name="), family, pointSize))
        changed << QStringLiteral(".gtkrc-2.0");
    if (fixQuotedLine(configPath(QStringLiteral("xsettingsd/xsettingsd.conf")), QStringLiteral("Gtk/FontName "), family, pointSize)) {
        changed << QStringLiteral("xsettingsd/xsettingsd.conf");
        reloadXSettingsd();
    }

    // Wayland apps: gsettings (directly, or through the settings portal).
    if (m_gsettings) {
        for (const QString &key : {QStringLiteral("font-name"), QStringLiteral("document-font-name")}) {
            const QString exact = GtkFontSize::exact(m_gsettings->value(key), family, pointSize);
            if (!exact.isEmpty()) {
                m_gsettings->setValue(key, exact);
                changed << QStringLiteral("gsettings ") + key;
            }
        }
    }
    return changed;
}

} // namespace ticktock::themes
