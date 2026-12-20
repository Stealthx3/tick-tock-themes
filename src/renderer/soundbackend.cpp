// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "soundbackend.h"

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QPluginLoader>

Q_LOGGING_CATEGORY(lcSoundBackend, "ticktock.themes.sound")

namespace ticktock::themes
{

namespace
{
struct Found {
    SoundBackend *backend = nullptr;
    QObject *instance = nullptr;
};

const Found &found()
{
    static const Found once = []() -> Found {
        if (qgetenv("TICKTOCK_SOUND_BACKEND") == "qt")
            return {};
        QStringList candidates;
        const QString named = qEnvironmentVariable("TICKTOCK_SOUND_PLUGIN");
        if (!named.isEmpty())
            candidates << named;
        const QStringList paths = QCoreApplication::libraryPaths();
        for (const QString &dir : paths)
            candidates << dir + QStringLiteral("/ticktock/ticktock_sound_pipewire");
        for (const QString &candidate : std::as_const(candidates)) {
            QPluginLoader loader(candidate);
            QObject *instance = loader.instance();
            auto *backend = qobject_cast<SoundBackend *>(instance);
            if (!backend)
                continue;
            if (!backend->isAvailable()) {
                qCInfo(lcSoundBackend) << "sound backend" << backend->name() << "has no server; feedback sounds play through Qt Multimedia";
                return {};
            }
            qCInfo(lcSoundBackend) << "feedback sounds play through" << backend->name();
            return {backend, instance};
        }
        return {};
    }();
    return once;
}
} // namespace

SoundBackend *soundBackend()
{
    return found().backend;
}

SoundLoops *soundLoops()
{
    return qobject_cast<SoundLoops *>(found().instance);
}

SoundLoopPitch *soundLoopPitch()
{
    return qobject_cast<SoundLoopPitch *>(found().instance);
}

} // namespace ticktock::themes
