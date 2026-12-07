// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The active theme's feedback sounds (rule 1.18). Plays them with Qt
// Multimedia's QSoundEffect, which measured as fast as a direct PipeWire
// stream on Qt's PipeWire backend (docs/status.md, "Check first"). Without Qt
// Multimedia in the build it stays silent, and in every build it reports each
// sound it plays or would play through played(), which looks use for the
// sound's visual partner and tests use to check what sounded.
//
// Rule 1.18's quiet times come from SoundGate, the process's one gate: silent
// behind a fullscreen app and in Do not disturb, ducked under playing media.
// `muted` stays as the host's own override on top.

#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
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
    /// A volume of the host's own on top of the person's [Sound] settings
    /// (which FeedbackSounds applies itself), 0 to 1. Default 1. Like the
    /// person's levels it is perceptual: the product of the levels is mapped
    /// to amplitude on Qt's logarithmic scale; the theme's `volume` is a gain.
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
    /// Per-event levels (event key to 0..1) that override nothing but their event.
    Q_PROPERTY(QVariantMap levels READ levels WRITE setLevels NOTIFY levelsChanged)
    /// Set by the host: behind fullscreen apps, in Do not disturb, or ducked
    /// under media (rule 1.18). Muted sounds are still reported by played().
    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY mutedChanged)
    /// Follows SoundGate (default true). A host that applies rule 1.18 itself,
    /// or plays a sound that must break through (a call), sets it false.
    Q_PROPERTY(bool gated READ isGated WRITE setGated NOTIFY gatedChanged)
    /// True while it plays nothing: muted, or gated and the gate is silent.
    Q_PROPERTY(bool silent READ isSilent NOTIFY silentChanged)
    /// Whether this build can play audio at all (Qt Multimedia found).
    Q_PROPERTY(bool audioAvailable READ audioAvailable CONSTANT)

public:
    explicit FeedbackSounds(QObject *parent = nullptr);
    ~FeedbackSounds() override;

    /// Plays the theme's sound for `event` ("open", "aim", "select", ...).
    /// Returns false when the theme has none for it (the event stays silent),
    /// or when the same event played less than EventGapMs ago: a burst (five
    /// notifications in one step) sounds once, and a sound never restarts
    /// itself mid-attack.
    /// The person's [Sound] settings apply on top of volume and levels:
    /// ThemeSounds none silences, FeedbackVolume and <Event>Level scale.
    Q_INVOKABLE bool play(const QString &event);

    /// The light ratchet tick for a place with a haptic tick: an aim
    /// crossing, a dial's detent, a reel's step (event "tick"). At most one
    /// per TickIntervalMs in the process; false when dropped for that, or
    /// when the theme has none. Returns at once.
    Q_INVOKABLE bool tick();
    static constexpr int TickIntervalMs = 28;
    /// The shortest gap between two plays of one event (other than "tick").
    static constexpr int EventGapMs = 150;

    Theme *theme() const;
    void setTheme(Theme *theme);
    qreal volume() const;
    void setVolume(qreal volume);
    QVariantMap levels() const;
    void setLevels(const QVariantMap &levels);
    bool isMuted() const;
    void setMuted(bool muted);
    bool isSilent() const;
    bool isGated() const;
    void setGated(bool gated);
    static bool audioAvailable();

Q_SIGNALS:
    void themeChanged();
    void volumeChanged();
    void levelsChanged();
    void mutedChanged();
    void gatedChanged();
    void silentChanged();
    /// A sound for `event` was played (or would have been, when muted, gated
    /// silent or with no audio output): its file and the volume it got (ducked
    /// under media, when gated).
    void played(const QString &event, const QUrl &url, qreal volume, bool audible);

private:
    void reload();

    QPointer<Theme> m_theme;
    ThemeSettings *m_settings = nullptr;
    qreal m_volume = 1;
    QVariantMap m_levels;
    bool m_muted = false;
    bool m_gated = true;
    bool m_silent = false;
    void updateSilent();
    /// Voices per event (TH-13): a QMultiHash, Voices effects per event.
    static constexpr int Voices = 2;
    QMultiHash<QString, QSoundEffect *> m_effects;
    int m_nextVoice = 0;
    QHash<QString, QElapsedTimer> m_lastPlayed;
    /// Events whose effect failed on this output (no device, or a format it
    /// refuses): not tried again until the outputs change, so a machine with
    /// no sound card logs one warning, not one per aim.
    QSet<QString> m_failed;
    bool m_noOutput = false;
};
