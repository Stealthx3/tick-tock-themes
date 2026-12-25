// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "trayapps.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QScreen>
#include <QSet>

namespace
{
const QStringList Days{QStringLiteral("Mon"), QStringLiteral("Tue"), QStringLiteral("Wed"), QStringLiteral("Thu"),
                       QStringLiteral("Fri"), QStringLiteral("Sat"), QStringLiteral("Sun")};
const QStringList Entries{QStringLiteral("Visibility"), QStringLiteral("FullScreen"), QStringLiteral("Screens"), QStringLiteral("Schedule")};
/// PLACEHOLDER (as in the old window): the range a new schedule starts with.
const QVariantMap NewRange{{QStringLiteral("days"), QVariantList{1, 2, 3, 4, 5}}, {QStringLiteral("from"), QStringLiteral("09:00")}, {QStringLiteral("to"), QStringLiteral("17:00")}};

KConfigGroup trayGroup()
{
    KSharedConfigPtr rc = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
    rc->reparseConfiguration();
    return KConfigGroup(rc, QStringLiteral("Timepiece")).group(QStringLiteral("TrayApps"));
}

bool isTime(const QString &t)
{
    static const QRegularExpression re(QStringLiteral("^([01][0-9]|2[0-3]):[0-5][0-9]$"));
    return re.match(t).hasMatch();
}
} // namespace

TrayAppsSettings::TrayAppsSettings(QObject *parent)
    : QObject(parent)
{
}

QVariantList TrayAppsSettings::apps() const
{
    return m_apps;
}

QStringList TrayAppsSettings::screens() const
{
    return m_screens;
}

bool TrayAppsSettings::timepieceRunning() const
{
    return m_running;
}

int TrayAppsSettings::revision() const
{
    return m_revision;
}

void TrayAppsSettings::refresh()
{
    m_running = false;
    m_fromTimepiece.clear();
    m_screens.clear();
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        auto call = [&bus](const QString &method) {
            const QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.ticktock.Timepiece"), QStringLiteral("/Timepiece"),
                                                                  QStringLiteral("org.ticktock.Timepiece"), method);
            return bus.call(m, QDBus::Block, 2000);
        };
        const QDBusMessage apps = call(QStringLiteral("TrayApps"));
        if (apps.type() == QDBusMessage::ReplyMessage && !apps.arguments().isEmpty()) {
            m_running = true;
            m_fromTimepiece = QJsonDocument::fromJson(apps.arguments().constFirst().toString().toUtf8()).array().toVariantList();
            const QDBusMessage screens = call(QStringLiteral("Screens"));
            if (screens.type() == QDBusMessage::ReplyMessage && !screens.arguments().isEmpty())
                m_screens = screens.arguments().constFirst().toStringList();
        }
    }
    if (m_screens.isEmpty()) {
        const auto list = QGuiApplication::screens();
        for (const QScreen *s : list)
            m_screens << s->name();
    }
    rebuildApps();
}

void TrayAppsSettings::useTimepieceAnswer(const QString &trayAppsJson, const QStringList &screens)
{
    m_running = true;
    m_fromTimepiece = QJsonDocument::fromJson(trayAppsJson.toUtf8()).array().toVariantList();
    m_screens = screens;
    rebuildApps();
}

void TrayAppsSettings::rebuildApps()
{
    m_apps = m_fromTimepiece;
    QSet<QString> seen;
    for (const QVariant &a : std::as_const(m_apps))
        seen.insert(a.toMap().value(QStringLiteral("key")).toString());
    // Apps with settings kept from before that the Timepiece did not list
    // (or all of them, without a running Timepiece).
    QStringList kept;
    for (auto it = m_saved.cbegin(); it != m_saved.cend(); ++it)
        kept << it.key();
    for (auto it = m_staged.cbegin(); it != m_staged.cend(); ++it)
        kept << it.key();
    kept.removeDuplicates();
    kept.sort();
    for (const QString &key : std::as_const(kept)) {
        if (seen.contains(key))
            continue;
        seen.insert(key);
        const bool status = key.startsWith(QLatin1String("status:"));
        m_apps << QVariantMap{{QStringLiteral("key"), key},
                              {QStringLiteral("label"), status ? key.mid(7) : key},
                              {QStringLiteral("icon"), QString()},
                              {QStringLiteral("running"), status},
                              {QStringLiteral("status"), status},
                              {QStringLiteral("defaultVisibility"), QStringLiteral("attention")},
                              {QStringLiteral("defaultSource"), QStringLiteral("default")}};
    }
    Q_EMIT appsChanged();
}

TrayAppsSettings::Settings TrayAppsSettings::read()
{
    Settings out;
    const KConfigGroup apps = trayGroup();
    const QStringList names = apps.groupList();
    for (const QString &key : names) {
        const KConfigGroup g = apps.group(key);
        QVariantMap v;
        if (g.hasKey("Visibility"))
            v.insert(QStringLiteral("Visibility"), g.readEntry("Visibility", QString()));
        if (g.readEntry("FullScreen", false))
            v.insert(QStringLiteral("FullScreen"), true);
        if (g.hasKey("Screens"))
            v.insert(QStringLiteral("Screens"), g.readEntry("Screens", QStringList()));
        if (g.hasKey("Schedule"))
            v.insert(QStringLiteral("Schedule"), g.readEntry("Schedule", QString()));
        if (!v.isEmpty())
            out.insert(key, v);
    }
    return out;
}

void TrayAppsSettings::stage(const QString &key, const QVariantMap &values)
{
    if (values.isEmpty())
        m_staged.remove(key);
    else
        m_staged.insert(key, values);
    ++m_revision;
    Q_EMIT changed();
}

QString TrayAppsSettings::visibility(const QString &key) const
{
    return m_staged.value(key).value(QStringLiteral("Visibility")).toString();
}

void TrayAppsSettings::setVisibility(const QString &key, const QString &value)
{
    QVariantMap v = m_staged.value(key);
    if (value.isEmpty())
        v.remove(QStringLiteral("Visibility"));
    else
        v.insert(QStringLiteral("Visibility"), value);
    stage(key, v);
}

bool TrayAppsSettings::fullScreen(const QString &key) const
{
    return m_staged.value(key).value(QStringLiteral("FullScreen")).toBool();
}

void TrayAppsSettings::setFullScreen(const QString &key, bool on)
{
    QVariantMap v = m_staged.value(key);
    if (on)
        v.insert(QStringLiteral("FullScreen"), true);
    else
        v.remove(QStringLiteral("FullScreen"));
    stage(key, v);
}

QString TrayAppsSettings::when(const QString &key) const
{
    const QVariantMap v = m_staged.value(key);
    if (v.contains(QStringLiteral("Schedule")))
        return QStringLiteral("schedule");
    if (v.contains(QStringLiteral("Screens")))
        return QStringLiteral("screens");
    return QStringLiteral("always");
}

void TrayAppsSettings::setWhen(const QString &key, const QString &value)
{
    if (value == when(key))
        return;
    QVariantMap v = m_staged.value(key);
    v.remove(QStringLiteral("Screens"));
    v.remove(QStringLiteral("Schedule"));
    if (value == QLatin1String("screens"))
        v.insert(QStringLiteral("Screens"), m_screens); // starts as every connected screen
    else if (value == QLatin1String("schedule"))
        v.insert(QStringLiteral("Schedule"), formatSchedule({NewRange}));
    stage(key, v);
}

QStringList TrayAppsSettings::screensFor(const QString &key) const
{
    QStringList names = m_screens;
    const QStringList kept = m_staged.value(key).value(QStringLiteral("Screens")).toStringList();
    for (const QString &n : kept) {
        if (!names.contains(n))
            names << n;
    }
    return names;
}

bool TrayAppsSettings::screenChosen(const QString &key, const QString &screen) const
{
    return m_staged.value(key).value(QStringLiteral("Screens")).toStringList().contains(screen);
}

void TrayAppsSettings::setScreenChosen(const QString &key, const QString &screen, bool on)
{
    QVariantMap v = m_staged.value(key);
    QStringList list = v.value(QStringLiteral("Screens")).toStringList();
    list.removeAll(screen);
    if (on)
        list << screen;
    v.insert(QStringLiteral("Screens"), list);
    stage(key, v);
}

QVariantList TrayAppsSettings::ranges(const QString &key) const
{
    return parseSchedule(m_staged.value(key).value(QStringLiteral("Schedule")).toString());
}

void TrayAppsSettings::editRange(const QString &key, int index, const QVariantMap &change)
{
    QVariantList list = ranges(key);
    if (index < 0)
        return;
    if (index >= list.size())
        list << NewRange;
    QVariantMap r = list.at(index).toMap();
    for (auto it = change.cbegin(); it != change.cend(); ++it) {
        if ((it.key() == QLatin1String("from") || it.key() == QLatin1String("to")) && !isTime(it.value().toString()))
            continue; // only a real time
        r.insert(it.key(), it.value());
    }
    list[index] = r;
    if (r.value(QStringLiteral("days")).toList().isEmpty())
        list.removeAt(index); // the dots are a range's only control
    QVariantMap v = m_staged.value(key);
    if (list.isEmpty())
        v.remove(QStringLiteral("Schedule"));
    else
        v.insert(QStringLiteral("Schedule"), formatSchedule(list));
    stage(key, v);
}

QVariantList TrayAppsSettings::parseSchedule(const QString &text)
{
    QVariantList out;
    const QStringList parts = text.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &raw : parts) {
        const QString part = raw.trimmed();
        const int space = part.lastIndexOf(QLatin1Char(' '));
        if (space < 0)
            continue;
        const QStringList times = part.mid(space + 1).split(QLatin1Char('-'));
        if (times.size() != 2 || !isTime(times.at(0)) || !isTime(times.at(1)))
            continue;
        QList<int> days;
        const QStringList tokens = part.left(space).split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const QString &t : tokens) {
            const QStringList span = t.trimmed().split(QLatin1Char('-'));
            const int a = Days.indexOf(span.at(0).trimmed());
            const int b = span.size() == 2 ? Days.indexOf(span.at(1).trimmed()) : a;
            if (a < 0 || b < 0)
                continue;
            for (int d = a;; d = (d + 1) % 7) {
                if (!days.contains(d + 1))
                    days << d + 1;
                if (d == b)
                    break;
            }
        }
        if (days.isEmpty())
            continue;
        std::sort(days.begin(), days.end());
        QVariantList dayList;
        for (int d : std::as_const(days))
            dayList << d;
        out << QVariantMap{{QStringLiteral("days"), dayList}, {QStringLiteral("from"), times.at(0)}, {QStringLiteral("to"), times.at(1)}};
    }
    return out;
}

QString TrayAppsSettings::formatSchedule(const QVariantList &ranges)
{
    QStringList parts;
    for (const QVariant &v : ranges) {
        const QVariantMap r = v.toMap();
        QList<int> days;
        for (const QVariant &d : r.value(QStringLiteral("days")).toList()) {
            const int n = d.toInt();
            if (n >= 1 && n <= 7 && !days.contains(n))
                days << n;
        }
        std::sort(days.begin(), days.end());
        QStringList names;
        for (int d : std::as_const(days))
            names << Days.at(d - 1);
        if (names.isEmpty())
            continue;
        parts << names.join(QLatin1Char(',')) + QLatin1Char(' ') + r.value(QStringLiteral("from")).toString() + QLatin1Char('-')
                + r.value(QStringLiteral("to")).toString();
    }
    return parts.join(QStringLiteral("; "));
}

void TrayAppsSettings::load()
{
    m_saved = read();
    m_staged = m_saved;
    refresh();
    ++m_revision;
    Q_EMIT changed();
}

void TrayAppsSettings::save()
{
    KConfigGroup apps = trayGroup();
    QStringList keys = m_saved.keys() + m_staged.keys();
    keys.removeDuplicates();
    for (const QString &key : std::as_const(keys)) {
        const QVariantMap before = m_saved.value(key), after = m_staged.value(key);
        if (before == after)
            continue;
        KConfigGroup g = apps.group(key);
        for (const QString &entry : Entries) {
            if (after.contains(entry))
                g.writeEntry(entry.toUtf8().constData(), after.value(entry), KConfig::Notify);
            else if (g.hasKey(entry))
                g.deleteEntry(entry, KConfig::Notify);
        }
        if (after.isEmpty() && g.keyList().isEmpty())
            g.deleteGroup(KConfig::Notify);
    }
    apps.sync();
    m_saved = m_staged;
    ++m_revision;
    Q_EMIT changed();
}

void TrayAppsSettings::defaults()
{
    m_staged.clear();
    rebuildApps();
    ++m_revision;
    Q_EMIT changed();
}

bool TrayAppsSettings::isSaveNeeded() const
{
    return m_saved != m_staged;
}

bool TrayAppsSettings::isDefaults() const
{
    return m_staged.isEmpty();
}
