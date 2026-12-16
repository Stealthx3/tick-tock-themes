// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "sampleloader.h"

#include "wavcheck.h"

#include <QCoreApplication>
#include <QPointer>
#include <QSoundEffect>

SampleLoader *SampleLoader::instance()
{
    static QPointer<SampleLoader> loader;
    if (!loader) {
        loader = new SampleLoader;
        // Not a child of the application object: by the time that deletes its
        // children no thread gets its events any more, so letting go of a file
        // still loading would wait for Qt's loading thread for ever.
        qAddPostRoutine([] {
            delete loader;
        });
    }
    return loader;
}

void SampleLoader::load(const QUrl &url)
{
    if (m_loading.contains(url))
        return;
    const QString problem = ticktock::themes::wavProblem(url);
    if (!problem.isEmpty()) {
        qWarning("FeedbackSounds: %s %s; its events stay silent", qPrintable(url.toString()), qPrintable(problem));
        Q_EMIT loaded(url, false);
        return;
    }
    auto *effect = new QSoundEffect(this);
    m_loading.insert(url, effect);
    connect(effect, &QSoundEffect::statusChanged, this, [this, url, effect] {
        settle(url, effect);
    });
    effect->setSource(url);
}

void SampleLoader::settle(const QUrl &url, QSoundEffect *effect)
{
    const QSoundEffect::Status status = effect->status();
    if (status == QSoundEffect::Loading || m_loading.value(url) != effect)
        return;
    m_loading.remove(url);
    m_done.append(effect);
    Q_EMIT loaded(url, status == QSoundEffect::Ready);
    if (m_loading.isEmpty()) {
        for (QSoundEffect *done : std::as_const(m_done))
            done->deleteLater();
        m_done.clear();
    }
}
