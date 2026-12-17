// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// When the shell's sounds go quiet (artbook rule 1.18): silent behind
// fullscreen apps and in Do not disturb, ducked under playing media. One gate
// per process, which every FeedbackSounds follows unless it opts out
// (FeedbackSounds.gated), so pies, controls, notifications and the Timepiece
// get the same rule from one place.
//
// - Do not disturb is tick-tock-notifications' (org.ticktock.Notifications,
//   property DoNotDisturb and signal DoNotDisturbChanged on /Notifications),
//   read when the service appears and followed after that, as the Table does.
// - Playing media is any MPRIS player (org.mpris.MediaPlayer2.*) whose
//   PlaybackStatus is Playing.
// - Fullscreen follows the Timepiece (org.ticktock.Timepiece, property
//   Presence on /Timepiece, announced with PropertiesChanged): "behind" is a
//   fullscreen app on top on its screen (rule 4.20), where the shell is
//   silent except for an incoming call (FeedbackSounds.overFullscreen;
//   maintainer, 2026-12-17). Without a Timepiece it stays false, unless a
//   host that can see windows sets it.
//
// Every property can also be set, which tests and hosts with a better source
// use; the session bus overrides them again when it reports a change. Without Qt D-Bus in the build only the setters work.

#pragma once

#include <QObject>
#include <qqmlregistration.h>

#include <memory>

class QJSEngine;
class QQmlEngine;

class SoundGate : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    /// A fullscreen app is in front (followed from the Timepiece).
    Q_PROPERTY(bool fullscreen READ fullscreen WRITE setFullscreen NOTIFY changed)
    /// Do not disturb is on (followed from tick-tock-notifications).
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY changed)
    /// A media player is playing (followed from MPRIS).
    Q_PROPERTY(bool mediaPlaying READ mediaPlaying WRITE setMediaPlaying NOTIFY changed)
    /// True when sounds must not play at all: fullscreen or Do not disturb.
    Q_PROPERTY(bool silent READ silent NOTIFY changed)
    /// The factor every gated sound's volume gets: DuckLevel while media
    /// plays, otherwise 1 (0 when silent).
    Q_PROPERTY(qreal factor READ factor NOTIFY changed)

public:
    /// PLACEHOLDER: how far feedback ducks under playing media (-6 dB). Rule
    /// 1.18 says "ducks", not how far; the Table's ambiance mutes instead
    /// (decision 39). Raised with the looks spec's owner.
    static constexpr qreal DuckLevel = 0.5;

    /// The process's gate (the QML singleton is the same object).
    static SoundGate *instance();
    static SoundGate *create(QQmlEngine *, QJSEngine *);
    ~SoundGate() override;

    bool fullscreen() const;
    void setFullscreen(bool on);
    bool doNotDisturb() const;
    void setDoNotDisturb(bool on);
    bool mediaPlaying() const;
    void setMediaPlaying(bool on);
    bool silent() const;
    qreal factor() const;

Q_SIGNALS:
    void changed();

private:
    explicit SoundGate(QObject *parent = nullptr);
    void followSessionBus();

    struct Private;
    std::unique_ptr<Private> d;
};
