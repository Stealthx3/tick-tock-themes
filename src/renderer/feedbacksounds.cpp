// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "feedbacksounds.h"

#include "themesettings.h"

#include <QElapsedTimer>
#include <QtGlobal>

#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
#include <QSoundEffect>
#endif

FeedbackSounds::FeedbackSounds(QObject *parent)
    : QObject(parent)
    , m_settings(new ThemeSettings(this))
{
}

bool FeedbackSounds::tick()
{
    return play(QStringLiteral("tick"));
}

FeedbackSounds::~FeedbackSounds() = default;

bool FeedbackSounds::audioAvailable()
{
    return TICKTOCK_THEMES_HAVE_MULTIMEDIA;
}

bool FeedbackSounds::play(const QString &event)
{
    if (!m_theme)
        return false;
    // A theme with no "tick" of its own ticks with its aim sound.
    const QString from = event == QLatin1String("tick") && !m_theme->sounds().contains(event) ? QStringLiteral("aim") : event;
    const QVariantMap sound = m_theme->sounds().value(from).toMap();
    if (sound.isEmpty())
        return false;
    if (event == QLatin1String("tick")) {
        // A fast sweep stays a light ratchet, not a buzz.
        static QElapsedTimer last;
        if (last.isValid() && last.elapsed() < TickIntervalMs)
            return false;
        last.start();
    }
    const QUrl url(sound.value(QStringLiteral("url")).toString());
    const qreal level = m_levels.contains(event) ? qBound(0.0, m_levels.value(event).toReal(), 1.0) : 1.0;
    const qreal own = m_settings->themeSounds() ? m_settings->feedbackVolume() * m_settings->soundLevels().value(event, 1.0).toReal() : 0.0;
    const qreal volume = own * qBound(0.0, m_volume, 1.0) * level * sound.value(QStringLiteral("volume")).toReal();
    bool audible = false;
#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
    if (!m_muted && volume > 0) {
        if (QSoundEffect *effect = m_effects.value(from)) {
            effect->setVolume(float(volume));
            effect->play();
            audible = true;
        }
    }
#endif
    Q_EMIT played(event, url, volume, audible);
    return true;
}

void FeedbackSounds::reload()
{
    qDeleteAll(m_effects);
    m_effects.clear();
#if TICKTOCK_THEMES_HAVE_MULTIMEDIA
    if (!m_theme)
        return;
    // Preloaded, so play() starts at once.
    const QVariantMap sounds = m_theme->sounds();
    for (auto it = sounds.begin(); it != sounds.end(); ++it) {
        auto *effect = new QSoundEffect(this);
        effect->setSource(QUrl(it.value().toMap().value(QStringLiteral("url")).toString()));
        m_effects.insert(it.key(), effect);
    }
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
