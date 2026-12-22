// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "globaltheme.h"

#if TICKTOCK_THEMES_HAVE_KDE
#include <KConfigGroup>
#include <KSharedConfig>
#endif

GlobalTheme::GlobalTheme(QObject *parent)
    : QObject(parent)
{
#if TICKTOCK_THEMES_HAVE_KDE
    const KSharedConfigPtr globals = KSharedConfig::openConfig(QStringLiteral("kdeglobals"), KConfig::NoGlobals);
    globals->reparseConfiguration();
    m_packageId = globals->group(QStringLiteral("KDE")).readEntry("LookAndFeelPackage", QString());
#endif
}

QString GlobalTheme::packageId() const
{
    return m_packageId;
}

bool GlobalTheme::isEmber() const
{
    return m_packageId == QLatin1String("org.ticktock.ember.desktop") || isEmberStill();
}

bool GlobalTheme::isEmberStill() const
{
    return m_packageId == QLatin1String("org.ticktock.ember.still.desktop");
}

#include "moc_globaltheme.cpp"
