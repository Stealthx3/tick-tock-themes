// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "themesettings.h"
#include "iconsource.h"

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
    bool themeSounds = true;
    qreal feedbackVolume = 1;
    qreal ambianceVolume = 1;
    QVariantMap soundLevels;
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
        if (group.name() == QLatin1String("Theme") || group.name() == QLatin1String("Sound"))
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

    const KConfigGroup sound(d->config, QStringLiteral("Sound"));
    const QString layer = sound.readEntry("ThemeSounds", QStringLiteral("theme"));
    // The schema's Enum stores the choice's name, or its index.
    const bool themeSounds = layer != QLatin1String("none") && layer != QLatin1String("1");
    const qreal master = qBound(0.0, sound.readEntry("FeedbackVolume", 1.0), 1.0);
    const qreal ambiance = qBound(0.0, sound.readEntry("AmbianceVolume", 1.0), 1.0);
    QVariantMap levels;
    const QStringList keys = sound.keyList();
    for (const QString &key : keys) {
        if (key.endsWith(QLatin1String("Level")) && key.size() > 5) {
            const QString event = key.at(0).toLower() + key.mid(1, key.size() - 6);
            levels.insert(event, qBound(0.0, sound.readEntry(key, 1.0), 1.0));
        }
    }
    if (themeSounds != d->themeSounds || master != d->feedbackVolume || ambiance != d->ambianceVolume || levels != d->soundLevels) {
        d->themeSounds = themeSounds;
        d->feedbackVolume = master;
        d->ambianceVolume = ambiance;
        d->soundLevels = levels;
        Q_EMIT soundChanged();
    }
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

void ThemeSettings::useIconSource(const QString &source)
{
    IconSource::instance()->setSource(source);
}

QString ThemeSettings::source() const
{
    return d->source;
}

bool ThemeSettings::themeSounds() const
{
    return d->themeSounds;
}

qreal ThemeSettings::feedbackVolume() const
{
    return d->feedbackVolume;
}

qreal ThemeSettings::ambianceVolume() const
{
    return d->ambianceVolume;
}

QVariantMap ThemeSettings::soundLevels() const
{
    return d->soundLevels;
}

QString ThemeSettings::name() const
{
    return d->name;
}

#include "moc_themesettings.cpp"
