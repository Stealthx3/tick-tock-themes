// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The shell's Theme settings, read from ~/.config/ticktockrc [Theme]
// (docs/settings-conventions.md; maintainer decision 18, 2026-12-01):
// `Source` ("ticktock" or "plasma") and `Name` (the Tick-Tock theme: a shipped
// name, an installed id or a folder; empty is Ember). ActiveTheme starts from
// them. Read only: the shell's settings page writes the group.
//
// TICKTOCK_THEME_SOURCE, when it names a source, wins over the file (for
// development and tests). Changes are followed live through KConfigWatcher.
// Without KDE Frameworks' KConfig it reads nothing: the defaults.

#pragma once

#include <QObject>
#include <QString>
#include <qqmlregistration.h>

#include <QVariantMap>
#include <memory>

class ThemeSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    /// "ticktock" (the default) or "plasma".
    Q_PROPERTY(QString source READ source NOTIFY changed)
    /// The Tick-Tock theme to load; empty is Ember.
    Q_PROPERTY(QString name READ name NOTIFY changed)
    /// The global animation speed is off (Plasma's AnimationDurationFactor
    /// 0, or before the move [Animation] AllEffects off; plasmaspeed.h):
    /// every animation is disabled, so anything that moves by itself keeps
    /// still (the startup splash).
    Q_PROPERTY(bool animationsOff READ animationsOff NOTIFY changed)
    /// AppIcons: draw apps with the Tick-Tock theme's own app icons, where it
    /// has them (the default; maintainer, 2026-12-16).
    Q_PROPERTY(bool appIcons READ appIcons NOTIFY changed)
    /// [Sound]: false when ThemeSounds is "none" (the one switch for all
    /// sound); Feedback volume; Ambiance volume (the Table's bed, 0..1,
    /// default 1); and the levels set per event (event key to 0..1).
    Q_PROPERTY(bool themeSounds READ themeSounds NOTIFY soundChanged)
    Q_PROPERTY(qreal feedbackVolume READ feedbackVolume NOTIFY soundChanged)
    Q_PROPERTY(qreal ambianceVolume READ ambianceVolume NOTIFY soundChanged)
    /// [Sound] AllSounds: the master over every category, the ambiance
    /// included (maintainer, 2026-12-08). The Table multiplies its ambiance by
    /// it; FeedbackSounds applies it itself.
    Q_PROPERTY(qreal allSounds READ allSounds NOTIFY soundChanged)
    /// [Sound] <Category>Volume, by category: "pies", "controls",
    /// "notifications", "timepiece" (0..1, default 1).
    Q_PROPERTY(QVariantMap categoryVolumes READ categoryVolumes NOTIFY soundChanged)
    Q_PROPERTY(QVariantMap soundLevels READ soundLevels NOTIFY soundChanged)

public:
    explicit ThemeSettings(QObject *parent = nullptr);
    ~ThemeSettings() override;

    QString source() const;
    QString name() const;
    bool animationsOff() const;
    bool appIcons() const;
    bool themeSounds() const;
    qreal feedbackVolume() const;
    qreal ambianceVolume() const;
    qreal allSounds() const;
    QVariantMap categoryVolumes() const;
    QVariantMap soundLevels() const;

    /// Reads the settings again (also done on every change it watches).
    Q_INVOKABLE void reload();
    /// Whose icons tt- names draw (iconsource.h): ActiveTheme's source.
    Q_INVOKABLE void useIconSource(const QString &source);
    /// The icon theme whose app icons ThemeIcon draws (the active theme's
    /// `icons.apps`), or empty: ActiveTheme's.
    Q_INVOKABLE void useAppIcons(const QString &iconTheme);

Q_SIGNALS:
    void changed();
    void soundChanged();

private:
    struct Private;
    std::unique_ptr<Private> d;
};
