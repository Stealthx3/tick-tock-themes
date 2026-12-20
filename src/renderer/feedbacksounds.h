// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The active theme's feedback sounds (rule 1.18). Plays them through the
// process's sound backend when one is installed (soundbackend.h: the native
// PipeWire stream "Tick-Tock sounds", which stays clean at the small quanta of
// calls and screen shares), else with Qt Multimedia's QSoundEffect (latency of
// both in docs/status.md, "Check first", and
// docs/status/2026-12-13-sound-pipewire.md). With neither it stays silent, and
// in every build it reports each
// sound it plays or would play through played(), which looks use for the
// sound's visual partner and tests use to check what sounded.
//
// Rule 1.18's quiet times come from SoundGate, the process's one gate: silent
// behind a fullscreen app and in Do not disturb, ducked under playing media.
// `muted` stays as the host's own override on top.

#pragma once

#include <QBasicTimer>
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
namespace ticktock::themes
{
class SoundBackend;
}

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
    /// Plays over a fullscreen app, where every other sound stops: an
    /// incoming call (rule 1.18, maintainer 2026-12-17). Do not disturb and
    /// ducking under media still apply. Default false.
    Q_PROPERTY(bool overFullscreen READ overFullscreen WRITE setOverFullscreen NOTIFY overFullscreenChanged)
    /// True while it plays nothing: muted, or gated and the gate is silent
    /// (behind a fullscreen app only when not overFullscreen).
    Q_PROPERTY(bool silent READ isSilent NOTIFY silentChanged)
    /// Which volume in Look and Sound this player's sounds follow: "pies",
    /// "controls", "notifications" or "timepiece". Empty (the default): by
    /// event (detent, notch and flips are controls; notification* and
    /// timepiece* their own; the rest pies). tick-tock-controls sets
    /// "controls", so its ticks follow the Controls volume.
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY categoryChanged)
    /// Whether the person's saved [Sound] settings apply (default true). A
    /// settings page previewing a level not yet applied sets it false and
    /// passes the unsaved product in `volume` (audit TH-16).
    Q_PROPERTY(bool followSettings READ followSettings WRITE setFollowSettings NOTIFY followSettingsChanged)
    /// Whether this build can play audio at all (a sound backend, or Qt
    /// Multimedia).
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
    /// `category`, when given, is the volume this one sound follows instead
    /// of the player's own (the controls play through the pie look's shared
    /// player and pass "controls").
    Q_INVOKABLE bool play(const QString &event, const QString &category = QString());

    /// The light ratchet tick for a place with a haptic tick: an aim
    /// crossing, a dial's detent, a reel's step (event "tick"). At most one
    /// per TickIntervalMs in the process; false when dropped for that, or
    /// when the theme has none. Returns at once.
    /// Ticks that come quickly are a little quieter, so a fast spin does not
    /// drown the chime that follows it (maintainer, 2026-12-17): from
    /// QuietFromMs since the last tick, QuietPerHalvingDb softer each time
    /// that pause halves, about 3.6 dB at the fastest (TickIntervalMs). A
    /// slow tick is as loud as before.
    Q_INVOKABLE bool tick(const QString &category = QString());
    static constexpr int TickIntervalMs = 28;
    static constexpr int QuietFromMs = 150;
    static constexpr double QuietPerHalvingDb = 1.5;
    /// The sound of a slide: a destructive slice being pulled toward its notch
    /// (the maintainer, 2026-12-20), a sound that follows the hand. `amount` is
    /// how far it is, 0 at the rim to 1 at the notch; call it on every move.
    /// The theme's "pull" sound loops while it lasts:
    /// - its pitch rises an octave on the way, to the file's own at 1, and it
    ///   is SlideQuietDb louder there than at the start; both go back down
    ///   with the hand;
    /// - a hand that stops leaves it at SlideRest of its level.
    /// Every volume rule of play() holds, at every moment (a level, Do not
    /// disturb coming on), with the notch's own level. Where nothing loops (no
    /// PipeWire backend), or with a theme without a "pull", the theme's ticks
    /// follow the hand instead, denser toward the notch (slideSteps()).
    /// False without a theme.
    Q_INVOKABLE bool slide(qreal amount, const QString &category = QString());
    /// The slide is over: snapped, let go, or back at the rim. Silent from the
    /// next cycle of the graph on; nothing rings on. Nothing without a slide.
    Q_INVOKABLE void endSlide();
    /// A slide is under way.
    bool isSliding() const;
    /// How many of the ratchet's ticks lie between the rim and `amount`.
    static constexpr double slideSteps(double amount)
    {
        return 4 * amount + 10 * amount * amount;
    }
    static constexpr double SlideQuietDb = 12;
    static constexpr double SlideRest = 0.2;

    /// The shortest gap between two plays of one event (other than "tick" and
    /// "detent", which follow the hand step by step: TickIntervalMs).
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
    QString category() const;
    bool followSettings() const;
    void setFollowSettings(bool follow);
    void setCategory(const QString &category);
    /// The category whose volume `event` follows here.
    QString categoryOf(const QString &event, const QString &category = QString()) const;
    bool isGated() const;
    void setGated(bool gated);
    bool overFullscreen() const;
    void setOverFullscreen(bool on);
    static bool audioAvailable();

Q_SIGNALS:
    void themeChanged();
    void volumeChanged();
    void levelsChanged();
    void mutedChanged();
    void gatedChanged();
    void overFullscreenChanged();
    void silentChanged();
    void categoryChanged();
    void followSettingsChanged();
    /// A sound for `event` was played (or would have been, when muted, gated
    /// silent or with no audio output): its file and the volume it got (ducked
    /// under media, when gated).
    void played(const QString &event, const QUrl &url, qreal volume, bool audible);

protected:
    void timerEvent(QTimerEvent *event) override;

private:
    /// The linear volume `event` gets now from the person's settings, the
    /// host, the theme's `sound` and the ducking; not the silences.
    qreal volumeOf(const QString &event, const QString &category, const QVariantMap &sound) const;
    /// The slide's volume and pitch as they are now, handed to its loop.
    void updateSlide();
    void reload();
    /// The file is decoded: its events get their voices (QSoundEffect only).
    void addVoices(const QUrl &url, bool ok);

    QPointer<Theme> m_theme;
    ThemeSettings *m_settings = nullptr;
    qreal m_volume = 1;
    QVariantMap m_levels;
    bool m_muted = false;
    bool m_gated = true;
    bool m_overFullscreen = false;
    bool m_silent = false;
    QString m_category;
    bool m_followSettings = true;
    void updateSilent();
    /// Voices per event (TH-13): a QMultiHash, Voices effects per event.
    static constexpr int Voices = 2;
    QMultiHash<QString, QSoundEffect *> m_effects;
    int m_nextVoice = 0;
    /// Events whose file is still being decoded (sampleloader.h), and the
    /// volume of those played meanwhile: they sound once it is.
    QHash<QString, QUrl> m_waiting;
    QHash<QString, float> m_playWhenLoaded;
    QHash<QString, QElapsedTimer> m_lastPlayed;
    /// Events whose effect failed on this output (no device, or a format it
    /// refuses): not tried again until the outputs change, so a machine with
    /// no sound card logs one warning, not one per aim.
    QSet<QString> m_failed;
    /// The process's sound backend (null: QSoundEffect), and each event's
    /// sound loaded into it.
    ticktock::themes::SoundBackend *m_backend = nullptr;
    QHash<QString, int> m_backendSounds;
    bool m_noOutput = false;

    /// The slide (slide()).
    bool m_sliding = false;
    QString m_slideCategory;
    qreal m_slideAmount = 0;
    qreal m_slideMoved = 0; ///< Since the last frame.
    qreal m_slideSpeed = 0; ///< 0 still to 1 quick, eased.
    int m_slideStep = 0; ///< The ratchet's.
    int m_slideLoop = -1; ///< Taken for one slide at a time.
    QBasicTimer m_slideTimer;
    QElapsedTimer m_slideClock;
    QBasicTimer m_slideRelease; ///< The loop is given back once it has faded.
};
