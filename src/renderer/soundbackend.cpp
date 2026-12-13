// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "soundbackend.h"

#include <QCoreApplication>
#include <QLoggingCategory>
#include <QPluginLoader>

Q_LOGGING_CATEGORY(lcSoundBackend, "ticktock.themes.sound")

namespace ticktock::themes
{

SoundBackend *soundBackend()
{
    static SoundBackend *const backend = []() -> SoundBackend * {
        if (qgetenv("TICKTOCK_SOUND_BACKEND") == "qt")
            return nullptr;
        QStringList candidates;
        const QString named = qEnvironmentVariable("TICKTOCK_SOUND_PLUGIN");
        if (!named.isEmpty())
            candidates << named;
        const QStringList paths = QCoreApplication::libraryPaths();
        for (const QString &dir : paths)
            candidates << dir + QStringLiteral("/ticktock/ticktock_sound_pipewire");
        for (const QString &candidate : std::as_const(candidates)) {
            QPluginLoader loader(candidate);
            auto *found = qobject_cast<SoundBackend *>(loader.instance());
            if (!found)
                continue;
            if (!found->isAvailable()) {
                qCInfo(lcSoundBackend) << "sound backend" << found->name() << "has no server; feedback sounds play through Qt Multimedia";
                return nullptr;
            }
            qCInfo(lcSoundBackend) << "feedback sounds play through" << found->name();
            return found;
        }
        return nullptr;
    }();
    return backend;
}

} // namespace ticktock::themes
