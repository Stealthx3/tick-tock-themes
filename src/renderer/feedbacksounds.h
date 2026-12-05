// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The active theme's feedback sounds (rule 1.18). Plays them with Qt
// Multimedia's QSoundEffect, which measured as fast as a direct PipeWire
// stream on Qt's PipeWire backend (docs/status.md, "Check first"). Without Qt
// Multimedia in the build it stays silent, and in every build it reports each
// sound it plays or would play through played(), which looks use for the
// sound's visual partner and tests use to check what sounded.

#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QUrl>
#include <QVariantMap>
#include <qqmlregistration.h>

#include "qmltheme.h"

class QSoundEffect;
class ThemeSettings;

class FeedbackSounds : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(Theme *theme READ theme WRITE setTheme NOTIFY themeChanged)
    /// The person's feedback volume with the All sounds master applied, 0 to 1.
    /// PLACEHOLDER default 1: the levels are guesses (shell settings list, "Sound").
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
    /// Per-event levels (event key to 0..1) that override nothing but their event.
    Q_PROPERTY(QVariantMap levels READ levels WRITE setLevels NOTIFY levelsChanged)
    /// Set by the host: behind fullscreen apps, in Do not disturb, or ducked
    /// under media (rule 1.18). Muted sounds are still reported by played().
    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY mutedChanged)
    /// Whether this build can play audio at all (Qt Multimedia found).
    Q_PROPERTY(bool audioAvailable READ audioAvailable CONSTANT)

public:
    explicit FeedbackSounds(QObject *parent = nullptr);
    ~FeedbackSounds() override;

    /// Plays the theme's sound for `event` ("open", "aim", "select", ...).
    /// Returns false when the theme has none for it (the event stays silent).
    /// The person's [Sound] settings apply on top of volume and levels:
    /// ThemeSounds none silences, FeedbackVolume and <Event>Level scale.
    Q_INVOKABLE bool play(const QString &event);

    /// The light ratchet tick for a place with a haptic tick: an aim
    /// crossing, a dial's detent, a reel's step (event "tick"). At most one
    /// per TickIntervalMs in the process; false when dropped for that, or
    /// when the theme has none. Returns at once.
    Q_INVOKABLE bool tick();
    static constexpr int TickIntervalMs = 28;

    Theme *theme() const;
    void setTheme(Theme *theme);
    qreal volume() const;
    void setVolume(qreal volume);
    QVariantMap levels() const;
    void setLevels(const QVariantMap &levels);
    bool isMuted() const;
    void setMuted(bool muted);
    static bool audioAvailable();

Q_SIGNALS:
    void themeChanged();
    void volumeChanged();
    void levelsChanged();
    void mutedChanged();
    /// A sound for `event` was played (or would have been, when muted or with
    /// no audio): its file and the volume it got.
    void played(const QString &event, const QUrl &url, qreal volume, bool audible);

private:
    void reload();

    QPointer<Theme> m_theme;
    ThemeSettings *m_settings = nullptr;
    qreal m_volume = 1;
    QVariantMap m_levels;
    bool m_muted = false;
    QHash<QString, QSoundEffect *> m_effects;
};
