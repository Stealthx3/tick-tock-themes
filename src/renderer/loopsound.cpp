// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "loopsound.h"

#include "soundbackend.h"

#include <QLoggingCategory>

#include <cmath>

Q_LOGGING_CATEGORY(lcLoopSound, "ticktock.themes.sound")

using ticktock::themes::soundBackend;
using ticktock::themes::soundLoops;

LoopSound::LoopSound(QObject *parent)
    : QObject(parent)
{
}

LoopSound::~LoopSound()
{
    if (m_loop >= 0)
        soundLoops()->stopLoop(m_loop);
}

QUrl LoopSound::source() const
{
    return m_source;
}

void LoopSound::setSource(const QUrl &source)
{
    if (source == m_source)
        return;
    m_source = source;
    if (m_loop >= 0) {
        soundLoops()->stopLoop(m_loop);
        m_loop = -1;
    }
    QString error;
    if (!source.isEmpty() && isAvailable()) {
        const int sound = soundBackend()->load(source.toString(), &error);
        if (sound >= 0) {
            m_loop = soundLoops()->startLoop(sound);
            if (m_loop < 0)
                error = QStringLiteral("no loop is free for %1").arg(source.toString());
        }
    }
    if (!error.isEmpty())
        qCWarning(lcLoopSound, "LoopSound: %s", qPrintable(error));
    setErrorString(error);
    apply();
    Q_EMIT sourceChanged();
}

qreal LoopSound::volume() const
{
    return m_volume;
}

void LoopSound::setVolume(qreal volume)
{
    volume = std::isfinite(volume) ? qBound(0.0, volume, 1.0) : 0.0;
    if (qFuzzyCompare(volume + 1, m_volume + 1))
        return;
    m_volume = volume;
    apply();
    Q_EMIT volumeChanged();
}

bool LoopSound::isPlaying() const
{
    return m_playing;
}

void LoopSound::setPlaying(bool playing)
{
    if (playing == m_playing)
        return;
    m_playing = playing;
    apply();
    Q_EMIT playingChanged();
}

bool LoopSound::isAvailable()
{
    return soundLoops() != nullptr;
}

QString LoopSound::errorString() const
{
    return m_error;
}

void LoopSound::apply()
{
    if (m_loop >= 0)
        soundLoops()->setLoopVolume(m_loop, m_playing ? float(m_volume) : 0.0f);
}

void LoopSound::setErrorString(const QString &error)
{
    if (error == m_error)
        return;
    m_error = error;
    Q_EMIT errorStringChanged();
}
