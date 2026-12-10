// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "themesettings.h"
#include "iconsource.h"

#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QStandardPaths>
#include <QTimer>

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
    qreal allSounds = 1;
    QVariantMap categoryVolumes;
    QVariantMap soundLevels;
#if TICKTOCK_THEMES_HAVE_KDE
    KSharedConfigPtr config;
    KConfigWatcher::Ptr watcher;
#endif
    QFileSystemWatcher *files = nullptr;
    QTimer *settle = nullptr;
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
    // The file itself too: in one run in two of the Table's e2e, plasmashell
    // never saw `kwriteconfig6 --notify`'s ConfigChanged for AmbianceVolume
    // (tick-tock-table#99), and a change written without --notify, by an
    // editor or a sync tool, sends none. reload() only emits on a real
    // change, so a write seen both ways is applied once.
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString file = dir + QStringLiteral("/ticktockrc");
    d->files = new QFileSystemWatcher(this);
    d->settle = new QTimer(this);
    d->settle->setSingleShot(true);
    d->settle->setInterval(100); // a save is a write and a rename
    auto watch = [this, dir, file] {
        // A save replaces the file, which drops a watch on it: watch it again,
        // or the folder until it exists.
        if (QFileInfo::exists(file)) {
            if (!d->files->files().contains(file))
                d->files->addPath(file);
        } else if (!d->files->directories().contains(dir) && QFileInfo::exists(dir)) {
            d->files->addPath(dir);
        }
    };
    connect(d->settle, &QTimer::timeout, this, [this, watch] {
        watch();
        reload();
    });
    connect(d->files, &QFileSystemWatcher::fileChanged, d->settle, qOverload<>(&QTimer::start));
    connect(d->files, &QFileSystemWatcher::directoryChanged, d->settle, qOverload<>(&QTimer::start));
    watch();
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
    const qreal all = qBound(0.0, sound.readEntry("AllSounds", 1.0), 1.0);
    QVariantMap categories;
    for (const auto &[key, entry] : {std::pair{"pies", "PiesVolume"}, std::pair{"controls", "ControlsVolume"},
                                     std::pair{"notifications", "NotificationsVolume"}, std::pair{"timepiece", "TimepieceVolume"}})
        categories.insert(QLatin1String(key), qBound(0.0, sound.readEntry(entry, 1.0), 1.0));
    QVariantMap levels;
    const QStringList keys = sound.keyList();
    for (const QString &key : keys) {
        if (key.endsWith(QLatin1String("Level")) && key.size() > 5) {
            const QString event = key.at(0).toLower() + key.mid(1, key.size() - 6);
            levels.insert(event, qBound(0.0, sound.readEntry(key, 1.0), 1.0));
        }
    }
    if (themeSounds != d->themeSounds || master != d->feedbackVolume || ambiance != d->ambianceVolume || all != d->allSounds
        || categories != d->categoryVolumes || levels != d->soundLevels) {
        d->allSounds = all;
        d->categoryVolumes = categories;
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

qreal ThemeSettings::allSounds() const
{
    return d->allSounds;
}

QVariantMap ThemeSettings::categoryVolumes() const
{
    return d->categoryVolumes;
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
