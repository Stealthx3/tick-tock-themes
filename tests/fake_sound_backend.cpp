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

class FakeSoundBackend : public QObject, public ticktock::themes::SoundBackend
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TickTockSoundBackend_iid)
    Q_INTERFACES(ticktock::themes::SoundBackend)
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
    QStringList calls() const
    {
        return m_calls;
    }

private:
    QStringList m_files;
    QStringList m_calls;
};

#include "fake_sound_backend.moc"
