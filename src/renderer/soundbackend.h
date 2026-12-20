// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Where FeedbackSounds plays its sounds when a sound backend is installed. A
// backend is a Qt plugin from the host layer: today ticktock_sound_pipewire, a
// native PipeWire stream (src/host/sound-pipewire). Without one, FeedbackSounds
// plays through Qt Multimedia's QSoundEffect, as before.
//
// Why a backend (2026-12-13): with a call or a screen share open, the graph runs
// at a small quantum. QSoundEffect reaches PipeWire through pipewire-pulse
// (Ubuntu's Qt has no PipeWire audio backend). Its stream underran there, on
// the maintainer's workstation, until nothing was heard. A native stream mixes
// on PipeWire's own real-time thread (docs/status/2026-12-13-sound-pipewire.md).
//
// Qt Core only: the renderer layer depends on Qt and KDE Frameworks, and the
// backend's own dependencies stay in the host layer.

#pragma once

#include <QString>
#include <QtPlugin>

namespace ticktock::themes
{

class SoundBackend
{
public:
    virtual ~SoundBackend() = default;

    /// "pipewire", for logs and tests.
    virtual QString name() const = 0;
    /// Whether it can play: it reached its sound server. Asked once, when the
    /// process looks for a backend; without a server, QSoundEffect plays.
    virtual bool isAvailable() = 0;
    /// Reads a WAV file once (a path, or a `file:` or `qrc:` URL). Returns a
    /// handle for play(), or -1 with the reason in `error`. Loading a file
    /// again returns the same handle.
    virtual int load(const QString &fileOrUrl, QString *error) = 0;
    /// Starts a loaded sound at a linear volume (0 to 1), mixed with any still
    /// playing. Returns at once; false when it cannot play now.
    virtual bool play(int sound, float volume) = 0;
    /// Silences every sound playing.
    virtual void stopAll() = 0;
};

/// Loops in the backend's own stream, for a sound that plays for a long time:
/// the Table's ambiance (LoopSound). A second interface of the same plugin, so
/// a backend without it (an older one, a test's) still plays feedback sounds.
///
/// Why (2026-12-16): Qt's media player decodes a 4 s loop again and again,
/// 189 wakeups and 15 ms of processor a second for as long as it plays. A
/// loop in the backend is decoded once and mixed in the stream the feedback
/// sounds use, which then wakes once a cycle.
class SoundLoops
{
public:
    virtual ~SoundLoops() = default;

    /// Starts `sound` (SoundBackend::load()'s handle) looping, silent until
    /// setLoopVolume(). Its last frame is followed by its first: no seam. A
    /// mono sound is spread over both channels 3 dB down in each, as Qt's
    /// media player plays it, so it keeps the loudness its file is mastered
    /// to. Returns a loop handle, or -1 when it cannot now.
    virtual int startLoop(int sound) = 0;
    /// The loop's linear volume (0 to 1), reached within one cycle of the
    /// graph, so changing it every frame of a fade never clicks. At 0 the loop
    /// keeps its place and the stream may rest; above 0 it plays (and the
    /// stream is woken, or connected again after the server restarted).
    virtual bool setLoopVolume(int loop, float volume) = 0;
    /// Ends the loop at once (fade its volume to 0 first for a soft end).
    virtual void stopLoop(int loop) = 0;
};

/// The pitch of those loops, for a sound that follows a movement (the slide of
/// a pulled slice, FeedbackSounds::slide()). A third interface of the same
/// plugin, so a backend with loops and no pitch (the shell's sound harness)
/// still loops, at the file's own pitch.
class SoundLoopPitch
{
public:
    virtual ~SoundLoopPitch() = default;

    /// How fast the loop is played (0.25 to 4; 1, the default, is the file as
    /// it is), and so its pitch. Reached within one cycle of the graph, as the
    /// volume is.
    virtual void setLoopRate(int loop, float rate) = 0;
};

/// The process's sound backend, found once: the plugin named by
/// TICKTOCK_SOUND_PLUGIN, else ticktock/ticktock_sound_pipewire in Qt's plugin
/// paths. Null when none is installed or none reaches its server, or when
/// TICKTOCK_SOUND_BACKEND=qt asks for QSoundEffect.
SoundBackend *soundBackend();

/// The same backend's loops: null without a backend, or when it has none.
SoundLoops *soundLoops();

/// The pitch of its loops: null without a backend, or when it has none.
SoundLoopPitch *soundLoopPitch();

} // namespace ticktock::themes

#define TickTockSoundBackend_iid "org.ticktock.themes.SoundBackend/1"
Q_DECLARE_INTERFACE(ticktock::themes::SoundBackend, TickTockSoundBackend_iid)
#define TickTockSoundLoops_iid "org.ticktock.themes.SoundLoops/1"
Q_DECLARE_INTERFACE(ticktock::themes::SoundLoops, TickTockSoundLoops_iid)
#define TickTockSoundLoopPitch_iid "org.ticktock.themes.SoundLoopPitch/1"
Q_DECLARE_INTERFACE(ticktock::themes::SoundLoopPitch, TickTockSoundLoopPitch_iid)
