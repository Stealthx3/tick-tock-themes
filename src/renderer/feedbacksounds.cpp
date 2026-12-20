// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "feedbacksounds.h"

#include "soundbackend.h"
#include "soundgate.h"
#include "themesettings.h"

#include <QElapsedTimer>
#include <QTimerEvent>
#include <algorithm>
#include <cmath>
#include <QtGlobal>

#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
#include <QAudioDevice>
#include <QMediaDevices>
#include <QSoundEffect>

#include "sampleloader.h"
#endif

namespace
{
/// A level as people hear it (a slider's 0..1) to the linear amplitude
/// QSoundEffect takes: Qt's logarithmic scale (QtAudio::convertVolume), so
/// half a slider is about -16 dB, not -6 dB (audit TH-08).
qreal perceived(qreal level)
{
    level = qBound(0.0, level, 1.0);
    return level > 0.99 ? 1.0 : -std::log(1 - level) / std::log(100.0);
}

const QString PullEvent = QStringLiteral("pull");
constexpr int SlideFrameMs = 16;
/// Longer than the longest cycle of the graph (8192 frames, 171 ms): the loop
/// is faded out before it is given back.
constexpr int SlideReleaseMs = 250;
} // namespace

FeedbackSounds::FeedbackSounds(QObject *parent)
    : QObject(parent)
    , m_settings(new ThemeSettings(this))
    , m_backend(ticktock::themes::soundBackend())
{
    connect(SoundGate::instance(), &SoundGate::changed, this, &FeedbackSounds::updateSilent);
    connect(this, &FeedbackSounds::mutedChanged, this, &FeedbackSounds::updateSilent);
    connect(this, &FeedbackSounds::gatedChanged, this, &FeedbackSounds::updateSilent);
    connect(this, &FeedbackSounds::overFullscreenChanged, this, &FeedbackSounds::updateSilent);
    updateSilent();
#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
    // With no output at all, nothing is tried (and nothing logged) until one
    // appears; a change of outputs also clears the events that failed.
    auto *devices = new QMediaDevices(this);
    m_noOutput = QMediaDevices::defaultAudioOutput().isNull();
    connect(devices, &QMediaDevices::audioOutputsChanged, this, [this] {
        m_noOutput = QMediaDevices::defaultAudioOutput().isNull();
        m_failed.clear();
        reload();
    });
    if (!m_backend)
        connect(SampleLoader::instance(), &SampleLoader::loaded, this, &FeedbackSounds::addVoices);
#endif
}

bool FeedbackSounds::tick(const QString &category)
{
    return play(QStringLiteral("tick"), category);
}

FeedbackSounds::~FeedbackSounds()
{
    if (m_slideLoop >= 0)
        ticktock::themes::soundLoops()->stopLoop(m_slideLoop);
}

bool FeedbackSounds::audioAvailable()
{
    return TICKTOCK_THEMES_HAVE_MULTIMEDIA || ticktock::themes::soundBackend();
}

bool FeedbackSounds::play(const QString &event, const QString &category)
{
    if (!m_theme || event == PullEvent) // a loop: slide()
        return false;
    // A theme with no "tick" of its own ticks with its aim sound.
    const QString from = event == QLatin1String("tick") && !m_theme->sounds().contains(event) ? QStringLiteral("aim") : event;
    const QVariantMap sound = m_theme->sounds().value(from).toMap();
    if (sound.isEmpty())
        return false;
    // A fast spin's ticks are a little quieter than a slow one's.
    qreal speed = 1.0;
    if (event == QLatin1String("tick")) {
        // A fast sweep stays a light ratchet, not a buzz.
        static QElapsedTimer last;
        const qint64 since = last.isValid() ? last.elapsed() : -1;
        if (since >= 0 && since < TickIntervalMs)
            return false;
        last.start();
        if (since >= 0 && since < QuietFromMs)
            speed = std::pow(10.0, -QuietPerHalvingDb * std::log2(double(QuietFromMs) / std::max<qint64>(since, TickIntervalMs)) / 20);
    } else {
        // A burst of one event sounds once (tick-tock-notifications NT-05). A
        // dial's steps are no burst: each is heard, at the tick's pace.
        const int gap = event == QLatin1String("detent") ? TickIntervalMs : EventGapMs;
        QElapsedTimer &last = m_lastPlayed[event];
        if (last.isValid() && last.elapsed() < gap)
            return false;
        last.start();
    }
    const QUrl url(sound.value(QStringLiteral("url")).toString());
    const qreal volume = volumeOf(event, category, sound) * speed;
    const bool silenced = isSilent();
    bool audible = false;
    if (m_backend) {
        // Mixed with whatever still plays: a sound never cuts itself off.
        const int id = m_backendSounds.value(from, -1);
        if (!silenced && volume > 0 && id >= 0 && !m_failed.contains(from)) {
            audible = m_backend->play(id, float(volume));
            if (!audible) {
                qWarning("FeedbackSounds: the %s backend could not play \"%s\"; not tried again until the outputs change",
                         qPrintable(m_backend->name()), qPrintable(from));
                m_failed.insert(from);
            }
        }
        Q_EMIT played(event, url, volume, audible);
        return true;
    }
#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
    if (!silenced && volume > 0 && !m_noOutput && !m_failed.contains(from)) {
        // Two voices per event: a sound played again while it still rings
        // starts on the idle one, instead of cutting itself off mid-wave
        // (audit TH-13: Petal's 220 ms pluck on every fast aim crossing).
        const QList<QSoundEffect *> voices = m_effects.values(from);
        QSoundEffect *effect = nullptr;
        for (QSoundEffect *v : voices) {
            if (!v->isPlaying()) {
                effect = v;
                break;
            }
        }
        if (!effect && !voices.isEmpty())
            effect = voices.at(m_nextVoice++ % voices.size());
        if (effect) {
            effect->setVolume(float(volume));
            effect->play();
            audible = effect->status() != QSoundEffect::Error;
        } else if (m_waiting.contains(from)) {
            // Still loading: it sounds as soon as its file is decoded.
            m_playWhenLoaded.insert(from, float(volume));
            audible = true;
        }
    }
#else
    Q_UNUSED(silenced)
#endif
    Q_EMIT played(event, url, volume, audible);
    return true;
}

qreal FeedbackSounds::volumeOf(const QString &event, const QString &category, const QVariantMap &sound) const
{
    const qreal level = m_levels.contains(event) ? qBound(0.0, m_levels.value(event).toReal(), 1.0) : 1.0;
    // The All sounds master, the category's volume, the old Feedback volume
    // (still read, no longer shown) and the event's own level.
    const qreal own = !m_followSettings ? 1.0
        : m_settings->themeSounds() ? m_settings->allSounds() * m_settings->categoryVolumes().value(categoryOf(event, category), 1.0).toReal()
            * m_settings->feedbackVolume() * m_settings->soundLevels().value(event == PullEvent ? QStringLiteral("notch") : event, 1.0).toReal()
                                    : 0.0;
    SoundGate *gate = SoundGate::instance();
    const qreal duck = m_gated && gate->mediaPlaying() ? SoundGate::DuckLevel : 1.0;
    // The person's levels are perceptual; the theme's own volume and the duck
    // are gains.
    return perceived(own * qBound(0.0, m_volume, 1.0) * level) * sound.value(QStringLiteral("volume")).toReal() * duck;
}

bool FeedbackSounds::isSliding() const
{
    return m_sliding;
}

bool FeedbackSounds::slide(qreal amount, const QString &category)
{
    if (!m_theme || !std::isfinite(amount))
        return false;
    amount = qBound(0.0, amount, 1.0);
    if (!m_sliding) {
        m_sliding = true;
        m_slideAmount = amount; // it may begin near the notch: brought back out of it
        m_slideMoved = 0;
        m_slideSpeed = 0;
        m_slideStep = int(slideSteps(amount));
        m_slideClock.start();
        m_slideTimer.start(SlideFrameMs, Qt::PreciseTimer, this);
    }
    m_slideCategory = category;
    m_slideMoved += std::abs(amount - m_slideAmount);
    m_slideAmount = amount;
    const QVariantMap sound = m_theme->sounds().value(PullEvent).toMap();
    if (!sound.isEmpty() && m_backendSounds.contains(PullEvent) && ticktock::themes::soundLoops())
        return true; // the timer follows it, at a steady pace however fast the moves come
    const int step = int(slideSteps(amount));
    if (step != m_slideStep) {
        m_slideStep = step;
        tick(category);
    }
    return true;
}

void FeedbackSounds::endSlide()
{
    if (!m_sliding)
        return;
    m_sliding = false;
    m_slideTimer.stop();
    if (m_slideLoop >= 0) {
        ticktock::themes::soundLoops()->setLoopVolume(m_slideLoop, 0);
        m_slideRelease.start(SlideReleaseMs, this);
    }
}

void FeedbackSounds::updateSlide()
{
    // How fast the hand moves, from still (0) to quick (1): half way at an
    // eighth of the pull a second. It is heard within a frame or two of
    // moving, and dies down over about a fifth of a second.
    const qreal ms = std::max<qint64>(1, m_slideClock.restart());
    const qreal perSecond = m_slideMoved * 1000 / ms;
    m_slideMoved = 0;
    const qreal speed = perSecond / (perSecond + 0.125);
    m_slideSpeed += (speed - m_slideSpeed) * (1 - std::exp(-ms / (speed > m_slideSpeed ? 30 : 150)));

    auto *loops = ticktock::themes::soundLoops();
    const int id = m_backendSounds.value(PullEvent, -1);
    if (!loops || id < 0 || !m_theme)
        return;
    const QVariantMap sound = m_theme->sounds().value(PullEvent).toMap();
    const qreal full = isSilent() ? 0 : volumeOf(PullEvent, m_slideCategory, sound);
    const qreal volume = full * std::pow(10, -SlideQuietDb * (1 - m_slideAmount) / 20) * (SlideRest + (1 - SlideRest) * m_slideSpeed);
    if (m_slideLoop < 0) {
        if (volume <= 0)
            return; // silent: nothing to start (it starts when that ends)
        m_slideLoop = loops->startLoop(id);
        if (m_slideLoop < 0)
            return; // every loop is taken for now
        Q_EMIT played(PullEvent, QUrl(sound.value(QStringLiteral("url")).toString()), full, true);
    }
    m_slideRelease.stop();
    if (auto *pitch = ticktock::themes::soundLoopPitch())
        pitch->setLoopRate(m_slideLoop, float(std::pow(2, m_slideAmount - 1)));
    loops->setLoopVolume(m_slideLoop, float(volume));
}

void FeedbackSounds::timerEvent(QTimerEvent *event)
{
    if (event->timerId() == m_slideTimer.timerId()) {
        updateSlide();
    } else if (event->timerId() == m_slideRelease.timerId()) {
        m_slideRelease.stop();
        ticktock::themes::soundLoops()->stopLoop(m_slideLoop);
        m_slideLoop = -1;
    } else {
        QObject::timerEvent(event);
    }
}

void FeedbackSounds::reload()
{
    if (m_slideLoop >= 0) { // another theme's sound from here on
        ticktock::themes::soundLoops()->stopLoop(m_slideLoop);
        m_slideLoop = -1;
        m_slideRelease.stop();
    }
    qDeleteAll(m_effects);
    m_effects.clear();
    m_waiting.clear();
    m_playWhenLoaded.clear();
    m_backendSounds.clear();
    if (m_backend) {
        if (!m_theme)
            return;
        // Decoded once (the backend keeps each file), so play() only queues it.
        const QVariantMap sounds = m_theme->sounds();
        for (auto it = sounds.begin(); it != sounds.end(); ++it) {
            QString error;
            const int id = m_backend->load(it.value().toMap().value(QStringLiteral("url")).toString(), &error);
            if (id < 0) {
                qWarning("FeedbackSounds: %s", qPrintable(error));
                m_failed.insert(it.key());
            } else {
                m_backendSounds.insert(it.key(), id);
            }
        }
        return;
    }
#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
    if (!m_theme)
        return;
    // Preloaded, so play() starts at once. The voices come in addVoices(), once
    // the file is decoded: asking Qt for it before can hang (sampleloader.h).
    const QVariantMap sounds = m_theme->sounds();
    for (auto it = sounds.begin(); it != sounds.end(); ++it) {
        const QUrl url(it.value().toMap().value(QStringLiteral("url")).toString());
        if (!url.isEmpty() && it.key() != PullEvent) // only a backend loops it (slide())
            m_waiting.insert(it.key(), url);
    }
    const QSet<QUrl> files(m_waiting.cbegin(), m_waiting.cend()); // events can share one
    for (const QUrl &file : files)
        SampleLoader::instance()->load(file);
#endif
}

void FeedbackSounds::addVoices(const QUrl &url, bool ok)
{
#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
    const QStringList events = m_waiting.keys(url);
    for (const QString &event : events) {
        m_waiting.remove(event);
        const float volume = m_playWhenLoaded.take(event); // 0: not asked for yet
        if (!ok) {
            m_failed.insert(event);
            continue;
        }
        QSoundEffect *effect = nullptr;
        for (int voice = 0; voice < Voices; ++voice) {
            effect = new QSoundEffect(this);
            connect(effect, &QSoundEffect::statusChanged, this, [this, effect, event] {
                if (effect->status() == QSoundEffect::Error)
                    m_failed.insert(event);
            });
            effect->setSource(url);
            m_effects.insert(event, effect);
        }
        if (volume > 0) {
            effect->setVolume(volume);
            effect->play();
        }
    }
#else
    Q_UNUSED(url)
    Q_UNUSED(ok)
#endif
}

Theme *FeedbackSounds::theme() const
{
    return m_theme;
}

void FeedbackSounds::setTheme(Theme *theme)
{
    if (theme == m_theme)
        return;
    if (m_theme)
        disconnect(m_theme, nullptr, this, nullptr);
    m_theme = theme;
    if (m_theme)
        connect(m_theme, &Theme::loaded, this, &FeedbackSounds::reload);
    reload();
    Q_EMIT themeChanged();
}

qreal FeedbackSounds::volume() const
{
    return m_volume;
}
void FeedbackSounds::setVolume(qreal volume)
{
    if (!qFuzzyCompare(volume, m_volume)) {
        m_volume = volume;
        Q_EMIT volumeChanged();
    }
}
QVariantMap FeedbackSounds::levels() const
{
    return m_levels;
}
void FeedbackSounds::setLevels(const QVariantMap &levels)
{
    if (levels != m_levels) {
        m_levels = levels;
        Q_EMIT levelsChanged();
    }
}
bool FeedbackSounds::isMuted() const
{
    return m_muted;
}
void FeedbackSounds::setMuted(bool muted)
{
    if (muted != m_muted) {
        m_muted = muted;
        Q_EMIT mutedChanged();
    }
}
QString FeedbackSounds::categoryOf(const QString &event, const QString &category) const
{
    if (!category.isEmpty())
        return category;
    if (!m_category.isEmpty())
        return m_category;
    if (event == QLatin1String("detent") || event == QLatin1String("notch") || event == PullEvent || event == QLatin1String("flip") || event == QLatin1String("flipOff"))
        return QStringLiteral("controls");
    if (event.startsWith(QLatin1String("notification")))
        return QStringLiteral("notifications");
    if (event.startsWith(QLatin1String("timepiece")))
        return QStringLiteral("timepiece");
    return QStringLiteral("pies");
}
bool FeedbackSounds::followSettings() const
{
    return m_followSettings;
}
void FeedbackSounds::setFollowSettings(bool follow)
{
    if (follow != m_followSettings) {
        m_followSettings = follow;
        Q_EMIT followSettingsChanged();
    }
}
QString FeedbackSounds::category() const
{
    return m_category;
}
void FeedbackSounds::setCategory(const QString &category)
{
    if (category != m_category) {
        m_category = category;
        Q_EMIT categoryChanged();
    }
}
bool FeedbackSounds::isSilent() const
{
    if (m_muted)
        return true;
    if (!m_gated)
        return false;
    const SoundGate *gate = SoundGate::instance();
    return gate->doNotDisturb() || (gate->fullscreen() && !m_overFullscreen);
}
void FeedbackSounds::updateSilent()
{
    const bool silent = isSilent();
    if (silent != m_silent) {
        m_silent = silent;
        Q_EMIT silentChanged();
    }
}
bool FeedbackSounds::overFullscreen() const
{
    return m_overFullscreen;
}

void FeedbackSounds::setOverFullscreen(bool on)
{
    if (on != m_overFullscreen) {
        m_overFullscreen = on;
        Q_EMIT overFullscreenChanged();
    }
}

bool FeedbackSounds::isGated() const
{
    return m_gated;
}
void FeedbackSounds::setGated(bool gated)
{
    if (gated != m_gated) {
        m_gated = gated;
        Q_EMIT gatedChanged();
    }
}
