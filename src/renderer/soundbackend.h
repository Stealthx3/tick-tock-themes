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

/// The process's sound backend, found once: the plugin named by
/// TICKTOCK_SOUND_PLUGIN, else ticktock/ticktock_sound_pipewire in Qt's plugin
/// paths. Null when none is installed or none reaches its server, or when
/// TICKTOCK_SOUND_BACKEND=qt asks for QSoundEffect.
SoundBackend *soundBackend();

} // namespace ticktock::themes

#define TickTockSoundBackend_iid "org.ticktock.themes.SoundBackend/1"
Q_DECLARE_INTERFACE(ticktock::themes::SoundBackend, TickTockSoundBackend_iid)
