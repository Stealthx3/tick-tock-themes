// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pipewiresoundbackend.h"

#include "wavclip.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

#include <QLoggingCategory>
#include <QTimer>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <chrono>

Q_LOGGING_CATEGORY(lcPipeWire, "ticktock.themes.sound.pipewire")

namespace ticktock::themes
{

namespace
{
/// The stream's name in pw-top and pavucontrol, its application's too.
constexpr const char *StreamName = "Tick-Tock sounds";

/// How long to leave a server that is not there alone.
constexpr int RetryMs = 1000;
} // namespace

struct PipeWireSoundBackend::Listeners {
    spa_hook core{};
    spa_hook stream{};
    pw_core_events coreEvents{};
    pw_stream_events streamEvents{};
};

PipeWireSoundBackend::PipeWireSoundBackend()
    : m_listeners(std::make_unique<Listeners>())
{
    pw_init(nullptr, nullptr);
    m_listeners->coreEvents.version = PW_VERSION_CORE_EVENTS;
    m_listeners->coreEvents.error = &PipeWireSoundBackend::onCoreError;
    m_listeners->streamEvents.version = PW_VERSION_STREAM_EVENTS;
    m_listeners->streamEvents.process = &PipeWireSoundBackend::onProcess;
}

PipeWireSoundBackend::~PipeWireSoundBackend()
{
    if (m_loop) {
        pw_thread_loop_lock(m_loop);
        disconnectStream();
        pw_thread_loop_unlock(m_loop);
        pw_thread_loop_stop(m_loop);
        if (m_context)
            pw_context_destroy(m_context);
        pw_thread_loop_destroy(m_loop);
    }
}

QString PipeWireSoundBackend::name() const
{
    return QStringLiteral("pipewire");
}

bool PipeWireSoundBackend::isAvailable()
{
    if (!m_tried) {
        m_tried = true;
        m_loop = pw_thread_loop_new("ticktock-sounds", nullptr);
        if (m_loop)
            m_context = pw_context_new(pw_thread_loop_get_loop(m_loop), nullptr, 0);
        if (m_context && pw_thread_loop_start(m_loop) == 0) {
            pw_thread_loop_lock(m_loop);
            m_available = connectStream();
            pw_thread_loop_unlock(m_loop);
        }
    }
    return m_available;
}

void PipeWireSoundBackend::disconnectStream()
{
    if (m_stream)
        pw_stream_destroy(m_stream); // and with it the real-time callback
    if (m_core)
        pw_core_disconnect(m_core);
    m_stream = nullptr;
    m_core = nullptr;
    m_active = false;
}

// The loop thread, holding the loop's lock. The stream cannot be taken down
// from in here: the next play() does.
void PipeWireSoundBackend::onCoreError(void *data, uint32_t id, int, int res, const char *message)
{
    if (id != PW_ID_CORE || res != -EPIPE)
        return;
    auto *self = static_cast<PipeWireSoundBackend *>(data);
    self->m_lost = true;
    qCInfo(lcPipeWire, "the sound server went away (%s); the next sound connects again", message);
    // A loop plays on with nobody asking for a sound: reconnect for it.
    QMetaObject::invokeMethod(self, &PipeWireSoundBackend::reconnectForLoops, Qt::QueuedConnection);
}

bool PipeWireSoundBackend::connectStream()
{
    m_lost = false;
    m_deactivating = false;
    // Synchronous for the local socket: null when no PipeWire is running.
    m_core = pw_context_connect(m_context, pw_properties_new(PW_KEY_APP_NAME, StreamName, nullptr), 0);
    if (!m_core)
        return false;
    m_listeners->core = {};
    pw_core_add_listener(m_core, &m_listeners->core, &m_listeners->coreEvents, this);
    m_stream = pw_stream_new(m_core, StreamName,
                             pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback", PW_KEY_MEDIA_ROLE, "Event", PW_KEY_NODE_NAME,
                                               StreamName, PW_KEY_NODE_DESCRIPTION, StreamName, PW_KEY_APP_NAME, StreamName, PW_KEY_MEDIA_NAME,
                                               "Feedback sounds", nullptr));
    if (!m_stream)
        return false;
    m_listeners->stream = {};
    pw_stream_add_listener(m_stream, &m_listeners->stream, &m_listeners->streamEvents, this);
    uint8_t buffer[1024];
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    spa_audio_info_raw info{};
    info.format = SPA_AUDIO_FORMAT_F32;
    info.rate = ClipRate;
    info.channels = 2;
    info.position[0] = SPA_AUDIO_CHANNEL_FL;
    info.position[1] = SPA_AUDIO_CHANNEL_FR;
    const spa_pod *params[1] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &info)};
    // Inactive until the first sound: not scheduled, nothing to underrun.
    const int rc = pw_stream_connect(m_stream, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                                     pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS
                                                     | PW_STREAM_FLAG_INACTIVE),
                                     params, 1);
    return rc == 0;
}

int PipeWireSoundBackend::load(const QString &fileOrUrl, QString *error)
{
    if (const auto it = m_byFile.constFind(fileOrUrl); it != m_byFile.cend())
        return *it;
    int channels = 2;
    std::vector<float> samples = readWavStereo(fileOrUrl, error, &channels);
    if (samples.empty())
        return -1;
    auto clip = std::make_unique<SoundMixer::Clip>();
    clip->channels = channels;
    clip->frames = uint32_t(samples.size() / 2);
    clip->samples = std::move(samples);
    m_clips.push_back(std::move(clip));
    const int id = int(m_clips.size()) - 1;
    m_byFile.insert(fileOrUrl, id);
    return id;
}

bool PipeWireSoundBackend::play(int sound, float volume)
{
    if (!isAvailable() || sound < 0 || sound >= int(m_clips.size()))
        return false;
    const int64_t now = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    const bool queued = m_mixer.play(m_clips[size_t(sound)].get(), volume, now);
    const bool connected = wake();
    // No server for now is no reason to give up on this sound for good, which
    // is what false means to the caller. With one, a full queue is: the
    // real-time side is far behind.
    return queued || !connected;
}

bool PipeWireSoundBackend::wake()
{
    pw_thread_loop_lock(m_loop);
    if ((m_lost || !m_stream) && (!m_lastTry.isValid() || m_lastTry.elapsed() >= RetryMs)) {
        disconnectStream();
        m_lastTry.start();
        if (!connectStream())
            m_lost = true;
    }
    const bool connected = m_stream && !m_lost;
    if (connected && !m_active) {
        pw_stream_set_active(m_stream, true);
        m_active = true;
    }
    pw_thread_loop_unlock(m_loop);
    return connected;
}

void PipeWireSoundBackend::stopAll()
{
    if (isAvailable())
        m_mixer.stopAll();
}

int PipeWireSoundBackend::startLoop(int sound)
{
    if (!isAvailable() || sound < 0 || sound >= int(m_clips.size()))
        return -1;
    const SoundMixer::Clip *clip = m_clips[size_t(sound)].get();
    const int loop = m_mixer.startLoop(clip);
    if (loop >= 0)
        m_loopScale[size_t(loop)] = clip->channels == 1 ? std::sqrt(0.5f) : 1.0f;
    return loop;
}

bool PipeWireSoundBackend::setLoopVolume(int loop, float volume)
{
    if (!isAvailable() || loop < 0 || loop >= SoundMixer::MaxLoops)
        return false;
    const float gain = std::isfinite(volume) ? std::clamp(volume, 0.0f, 1.0f) * m_loopScale[size_t(loop)] : 0.0f;
    m_mixer.setLoopGain(loop, gain);
    if (gain > 0 && !wake())
        reconnectForLoops();
    return true;
}

void PipeWireSoundBackend::stopLoop(int loop)
{
    if (isAvailable())
        m_mixer.stopLoop(loop);
}

void PipeWireSoundBackend::setLoopRate(int loop, float rate)
{
    if (isAvailable())
        m_mixer.setLoopRate(loop, rate);
}

void PipeWireSoundBackend::reconnectForLoops()
{
    if (m_retrying || !m_mixer.loopsAudible())
        return;
    if (wake())
        return;
    // No server yet: once a second until there is one, or the loops are quiet.
    m_retrying = true;
    QTimer::singleShot(RetryMs, this, [this] {
        m_retrying = false;
        reconnectForLoops();
    });
}

int PipeWireSoundBackend::frames(int sound) const
{
    return sound >= 0 && sound < int(m_clips.size()) ? int(m_clips[size_t(sound)]->frames) : -1;
}

bool PipeWireSoundBackend::streamActive() const
{
    if (!m_loop)
        return false;
    pw_thread_loop_lock(m_loop);
    const bool active = m_active;
    pw_thread_loop_unlock(m_loop);
    return active;
}

int PipeWireSoundBackend::played() const
{
    return m_mixer.taken();
}

void PipeWireSoundBackend::onProcess(void *data)
{
    static_cast<PipeWireSoundBackend *>(data)->process();
}

// The real-time thread: no locks, no allocation, no logging.
void PipeWireSoundBackend::process()
{
    pw_buffer *b = pw_stream_dequeue_buffer(m_stream);
    if (!b)
        return;
    spa_buffer *buf = b->buffer;
    auto *out = static_cast<float *>(buf->datas[0].data);
    if (!out) {
        pw_stream_queue_buffer(m_stream, b);
        return;
    }
    constexpr uint32_t stride = 2 * sizeof(float);
    uint32_t n = buf->datas[0].maxsize / stride;
    if (b->requested)
        n = std::min<uint32_t>(n, uint32_t(b->requested));

    m_mixer.mix(out, n);

    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = int32_t(stride);
    buf->datas[0].chunk->size = n * stride;
    pw_stream_queue_buffer(m_stream, b);

    // Quiet long enough: ask the loop thread to make the stream inactive, once
    // until it has answered.
    if (m_mixer.resting() && !m_deactivating.exchange(true))
        pw_loop_invoke(pw_thread_loop_get_loop(m_loop), &PipeWireSoundBackend::onDeactivate, 0, nullptr, 0, false, this);
}

// The loop thread, holding the loop's lock.
int PipeWireSoundBackend::onDeactivate(spa_loop *, bool, uint32_t, const void *, size_t, void *userData)
{
    auto *self = static_cast<PipeWireSoundBackend *>(userData);
    // Whatever the answer, the next quiet cycle may ask again: a loop that was
    // heard and silenced between two cycles leaves the mixer nothing to tell
    // it by, and the stream would stay on.
    self->m_deactivating = false;
    // Not if play() asked for a sound since.
    if (!self->m_mixer.resting())
        return 0;
    if (self->m_active) {
        pw_stream_set_active(self->m_stream, false);
        self->m_active = false;
    }
    return 0;
}

} // namespace ticktock::themes
