// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "emberfonts.h"

#include <KConfig>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QStandardPaths>

namespace ticktock::themes
{

namespace
{
// The keys a global theme's fonts are written to (Plasma's KLookAndFeelManager).
const QList<std::pair<QString, QStringList>> kFontKeys = {
    {QStringLiteral("General"), {QStringLiteral("font"), QStringLiteral("fixed"), QStringLiteral("menuFont"), QStringLiteral("toolBarFont"), QStringLiteral("smallestReadableFont")}},
    {QStringLiteral("WM"), {QStringLiteral("activeFont")}},
};
} // namespace

EmberFonts::EmberFonts(const QString &emberDefaults)
    : m_emberDefaults(emberDefaults)
{
    if (m_emberDefaults.isEmpty())
        m_emberDefaults = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                 QStringLiteral("plasma/look-and-feel/org.ticktock.ember.desktop/contents/defaults"));
}

bool EmberFonts::emberChosen()
{
    KSharedConfig::Ptr globals = KSharedConfig::openConfig(QStringLiteral("kdeglobals"), KConfig::NoGlobals);
    globals->reparseConfiguration();
    return globals->group(QStringLiteral("KDE")).readEntry("LookAndFeelPackage", QString()).startsWith(QLatin1String("org.ticktock.ember"));
}

QHash<QString, QStringList> EmberFonts::fontKeys()
{
    QHash<QString, QStringList> keys;
    for (const auto &[group, names] : kFontKeys)
        keys[group] = names;
    return keys;
}

QHash<QString, QStringList> EmberFonts::sync()
{
    QHash<QString, QStringList> removed;
    if (emberChosen() || m_emberDefaults.isEmpty())
        return removed;

    const KConfig ember(m_emberDefaults, KConfig::SimpleConfig);
    const KConfigGroup emberGlobals(&ember, QStringLiteral("kdeglobals"));
    KConfig defaults(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kdedefaults/kdeglobals"),
                     KConfig::SimpleConfig);
    for (const auto &[group, keys] : kFontKeys) {
        KConfigGroup current(&defaults, group);
        for (const QString &key : keys) {
            const QString emberValue = emberGlobals.group(group).readEntry(key, QString());
            if (!emberValue.isEmpty() && current.readEntry(key, QString()) == emberValue) {
                current.deleteEntry(key);
                removed[group] << key;
            }
        }
    }
    if (!removed.isEmpty())
        defaults.sync();
    return removed;
}

EmberFonts::KonsoleChange EmberFonts::syncKonsole()
{
    KSharedConfig::Ptr konsole = KSharedConfig::openConfig(QStringLiteral("konsolerc"), KConfig::NoGlobals);
    konsole->reparseConfiguration();
    KConfigGroup entry = konsole->group(QStringLiteral("Desktop Entry"));
    const QString current = entry.readEntry("DefaultProfile", QString());
    const QString ours = QLatin1String(KonsoleProfile);
    if (emberChosen() && current.isEmpty()) {
        entry.writeEntry("DefaultProfile", ours);
        konsole->sync();
        return KonsoleChange::Set;
    }
    if (!emberChosen() && current == ours) {
        entry.deleteEntry("DefaultProfile");
        konsole->sync();
        return KonsoleChange::Removed;
    }
    return KonsoleChange::None;
}

} // namespace ticktock::themes
