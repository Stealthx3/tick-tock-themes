// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A sound looped in the shell's own sound stream (soundbackend.h, SoundLoops):
// the Table's ambiance. Decoded once and mixed with the feedback sounds, so
// while it plays the process wakes once a cycle of the graph instead of for
// Qt's media player decoding it again and again (2026-12-16: 189 wakeups a
// second with the media player).
//
// A plain player: the host applies the volume rules (settings, rule 1.18) and
// its own fades, and sets `volume` as often as it likes; each change is
// reached within one cycle, without a click. Where there is no backend that
// loops (no PipeWire, TICKTOCK_SOUND_BACKEND=qt, a build without the plugin),
// `available` is false and the host plays the sound another way.

#pragma once

#include <QObject>
#include <QUrl>
#include <qqmlregistration.h>

class LoopSound : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /// A WAV file (as the theme format's sounds), or empty for none. A new
    /// source starts at once from its beginning: fade `volume` to 0 first for
    /// a soft change.
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    /// The linear volume, 0 to 1 (an amplitude, as QAudioOutput's). A mono
    /// file is spread over both channels 3 dB down in each.
    Q_PROPERTY(qreal volume READ volume WRITE setVolume NOTIFY volumeChanged)
    /// Plays while true; false pauses, keeping its place.
    Q_PROPERTY(bool playing READ isPlaying WRITE setPlaying NOTIFY playingChanged)
    /// Whether the process's sound backend loops sounds.
    Q_PROPERTY(bool available READ isAvailable CONSTANT)
    /// Why the source cannot play, or empty.
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    explicit LoopSound(QObject *parent = nullptr);
    ~LoopSound() override;

    QUrl source() const;
    void setSource(const QUrl &source);
    qreal volume() const;
    void setVolume(qreal volume);
    bool isPlaying() const;
    void setPlaying(bool playing);
    static bool isAvailable();
    QString errorString() const;

Q_SIGNALS:
    void sourceChanged();
    void volumeChanged();
    void playingChanged();
    void errorStringChanged();

private:
    void apply();
    void setErrorString(const QString &error);

    QUrl m_source;
    qreal m_volume = 1;
    bool m_playing = false;
    int m_loop = -1;
    QString m_error;
};
