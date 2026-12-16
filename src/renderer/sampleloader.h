// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Loads the sounds FeedbackSounds plays through QSoundEffect, each file once at
// a time in the whole process.
//
// Why (2026-12-15): in Qt 6.8 and 6.9, asking for a file that is still being
// decoded can hang the main thread for good. QSampleCache::requestSample()
// holds the cache's mutex while it waits for the sample's, and the loading
// thread holds the sample's while it waits for the cache's. Qt's cache is one
// for the process, so a second voice, a second event with the same file and a
// second FeedbackSounds could each do it. Qt 6.10 loads in another way and has
// no such lock. Until 6.8 and 6.9 are out of range, nobody asks for a file
// before loaded() has said it is decoded; from then on Qt gives it at once.
//
// Main thread only, as QSoundEffect is.

#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QUrl>

class QSoundEffect;

class SampleLoader : public QObject
{
    Q_OBJECT

public:
    /// The process's loader. It goes as the application object begins to, so
    /// Qt's loading thread is done while it can still finish, and before Qt's
    /// cache is destroyed.
    static SampleLoader *instance();

    /// Loads a file, unless it is being loaded already: loaded() follows in
    /// both cases. It can come before load() returns, when Qt has the file or
    /// the file is not whole (wavcheck.h): Qt is never given such a file.
    void load(const QUrl &url);

Q_SIGNALS:
    /// The file is decoded (`ok`), or cannot play here. While this is emitted
    /// the decoded file is kept, so a QSoundEffect set to it now is ready at
    /// once.
    void loaded(const QUrl &url, bool ok);

private:
    using QObject::QObject;
    void settle(const QUrl &url, QSoundEffect *effect);

    QHash<QUrl, QSoundEffect *> m_loading;
    /// Effects whose load is over. Letting go of a file nobody else uses waits
    /// for Qt's whole loading thread, so they go when nothing loads any more.
    QList<QSoundEffect *> m_done;
};
