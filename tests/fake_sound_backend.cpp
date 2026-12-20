// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// A sound backend that only records what FeedbackSounds asks of it
// (feedback_backend_test).

#include "soundbackend.h"

#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QUrl>

class FakeSoundBackend : public QObject, public ticktock::themes::SoundBackend, public ticktock::themes::SoundLoops, public ticktock::themes::SoundLoopPitch
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TickTockSoundBackend_iid)
    Q_INTERFACES(ticktock::themes::SoundBackend ticktock::themes::SoundLoops ticktock::themes::SoundLoopPitch)
    Q_PROPERTY(QStringList calls READ calls)

public:
    QString name() const override
    {
        return QStringLiteral("fake");
    }
    bool isAvailable() override
    {
        return true;
    }
    int load(const QString &fileOrUrl, QString *error) override
    {
        const QString path = fileOrUrl.startsWith(QLatin1String("qrc:")) ? fileOrUrl.mid(3) : fileOrUrl.startsWith(QLatin1String("file:")) ? QUrl(fileOrUrl).toLocalFile() : fileOrUrl;
        if (!QFile::exists(path)) {
            *error = QStringLiteral("cannot read %1").arg(fileOrUrl);
            return -1;
        }
        m_files << fileOrUrl;
        m_calls << QStringLiteral("load %1").arg(QFileInfo(path).fileName());
        return int(m_files.size()) - 1;
    }
    bool play(int sound, float volume) override
    {
        m_calls << QStringLiteral("play %1 %2").arg(QFileInfo(m_files.value(sound)).fileName()).arg(double(volume), 0, 'f', 3);
        return true;
    }
    void stopAll() override
    {
        m_calls << QStringLiteral("stop");
    }
    int startLoop(int sound) override
    {
        if (sound < 0 || sound >= m_files.size())
            return -1;
        m_calls << QStringLiteral("loop %1 %2").arg(m_loops).arg(QFileInfo(m_files.value(sound)).fileName());
        return m_loops++;
    }
    bool setLoopVolume(int loop, float volume) override
    {
        m_calls << QStringLiteral("loop %1 volume %2").arg(loop).arg(double(volume), 0, 'f', 3);
        return true;
    }
    void stopLoop(int loop) override
    {
        m_calls << QStringLiteral("loop %1 stop").arg(loop);
    }
    void setLoopRate(int loop, float rate) override
    {
        m_calls << QStringLiteral("loop %1 rate %2").arg(loop).arg(double(rate), 0, 'f', 3);
    }
    QStringList calls() const
    {
        return m_calls;
    }

private:
    QStringList m_files;
    QStringList m_calls;
    int m_loops = 0;
};

#include "fake_sound_backend.moc"
