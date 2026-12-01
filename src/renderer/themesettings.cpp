// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "themesettings.h"

#if TICKTOCK_THEMES_HAVE_KDE
#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>
#endif

namespace
{
bool isSource(const QString &s)
{
    return s == QLatin1String("ticktock") || s == QLatin1String("plasma");
}
} // namespace

struct ThemeSettings::Private {
    QString source = QStringLiteral("ticktock");
    QString name;
#if TICKTOCK_THEMES_HAVE_KDE
    KSharedConfigPtr config;
    KConfigWatcher::Ptr watcher;
#endif
};

ThemeSettings::ThemeSettings(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
#if TICKTOCK_THEMES_HAVE_KDE
    d->config = KSharedConfig::openConfig(QStringLiteral("ticktockrc"));
    d->watcher = KConfigWatcher::create(d->config);
    connect(d->watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == QLatin1String("Theme"))
            reload();
    });
#endif
    reload();
}

ThemeSettings::~ThemeSettings() = default;

void ThemeSettings::reload()
{
    QString source = QStringLiteral("ticktock");
    QString name;
#if TICKTOCK_THEMES_HAVE_KDE
    d->config->reparseConfiguration();
    const KConfigGroup theme(d->config, QStringLiteral("Theme"));
    const QString fromFile = theme.readEntry("Source", QString());
    if (isSource(fromFile))
        source = fromFile;
    name = theme.readEntry("Name", QString());
#endif
    const QString fromEnvironment = qEnvironmentVariable("TICKTOCK_THEME_SOURCE");
    if (isSource(fromEnvironment))
        source = fromEnvironment;
    if (source == d->source && name == d->name)
        return;
    d->source = source;
    d->name = name;
    Q_EMIT changed();
}

QString ThemeSettings::source() const
{
    return d->source;
}

QString ThemeSettings::name() const
{
    return d->name;
}

#include "moc_themesettings.cpp"
