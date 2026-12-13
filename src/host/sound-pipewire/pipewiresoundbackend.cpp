// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "pipewiresoundbackend.h"

#include "wavclip.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

#include <algorithm>
#include <cstring>

namespace ticktock::themes
{

namespace
{
/// The stream's name in pw-top and pavucontrol, its application's too.
constexpr const char *StreamName = "Tick-Tock sounds";

const pw_stream_events streamEvents = [] {
    pw_stream_events e{};
    e.version = PW_VERSION_STREAM_EVENTS;
    return e;
}();
} // namespace

PipeWireSoundBackend::PipeWireSoundBackend()
{
    pw_init(nullptr, nullptr);
}

PipeWireSoundBackend::~PipeWireSoundBackend()
{
    if (m_loop) {
        pw_thread_loop_lock(m_loop);
        if (m_stream)
            pw_stream_destroy(m_stream);
        if (m_core)
            pw_core_disconnect(m_core);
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
        m_available = connectStream();
    }
    return m_available;
}

bool PipeWireSoundBackend::connectStream()
{
    static pw_stream_events events = streamEvents;
    events.process = &PipeWireSoundBackend::onProcess;

    m_loop = pw_thread_loop_new("ticktock-sounds", nullptr);
    if (!m_loop)
        return false;
    m_context = pw_context_new(pw_thread_loop_get_loop(m_loop), nullptr, 0);
    if (!m_context || pw_thread_loop_start(m_loop) != 0)
        return false;
    pw_thread_loop_lock(m_loop);
    // Synchronous for the local socket: null when no PipeWire is running.
    m_core = pw_context_connect(m_context, pw_properties_new(PW_KEY_APP_NAME, StreamName, nullptr), 0);
    if (!m_core) {
        pw_thread_loop_unlock(m_loop);
        return false;
    }
    m_stream = pw_stream_new(m_core, StreamName,
                             pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback", PW_KEY_MEDIA_ROLE, "Event", PW_KEY_NODE_NAME,
                                               StreamName, PW_KEY_NODE_DESCRIPTION, StreamName, PW_KEY_APP_NAME, StreamName, PW_KEY_MEDIA_NAME,
                                               "Feedback sounds", nullptr));
    if (!m_stream) {
        pw_thread_loop_unlock(m_loop);
        return false;
    }
    static spa_hook listener;
    pw_stream_add_listener(m_stream, &listener, &events, this);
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
    pw_thread_loop_unlock(m_loop);
    return rc == 0;
}

int PipeWireSoundBackend::load(const QString &fileOrUrl, QString *error)
{
    if (const auto it = m_byFile.constFind(fileOrUrl); it != m_byFile.cend())
        return *it;
    std::vector<float> samples = readWavStereo(fileOrUrl, error);
    if (samples.empty())
        return -1;
    auto clip = std::make_unique<Clip>();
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
    {
        QMutexLocker locker(&m_produce);
        const uint32_t head = m_head.load(std::memory_order_relaxed);
        if (head - m_tail.load(std::memory_order_acquire) >= RingSize)
            return false; // the real-time side is far behind: drop this one
        m_ring[head % RingSize] = Command{m_clips[size_t(sound)].get(), std::clamp(volume, 0.0f, 1.0f)};
        m_head.store(head + 1, std::memory_order_release);
    }
    pw_thread_loop_lock(m_loop);
    if (!m_active) {
        pw_stream_set_active(m_stream, true);
        m_active = true;
    }
    pw_thread_loop_unlock(m_loop);
    return true;
}

void PipeWireSoundBackend::stopAll()
{
    if (!isAvailable())
        return;
    QMutexLocker locker(&m_produce);
    const uint32_t head = m_head.load(std::memory_order_relaxed);
    if (head - m_tail.load(std::memory_order_acquire) >= RingSize)
        return;
    m_ring[head % RingSize] = Command{};
    m_head.store(head + 1, std::memory_order_release);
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
    return m_taken.load(std::memory_order_acquire);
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

    // New sounds: each takes a free voice, or the one furthest along.
    const uint32_t head = m_head.load(std::memory_order_acquire);
    uint32_t tail = m_tail.load(std::memory_order_relaxed);
    int taken = 0;
    for (; tail != head; ++tail) {
        const Command &c = m_ring[tail % RingSize];
        if (!c.clip) {
            for (Voice &v : m_voices)
                v.clip = nullptr;
            continue;
        }
        Voice *slot = &m_voices[0];
        for (Voice &v : m_voices) {
            if (!v.clip) {
                slot = &v;
                break;
            }
            if (v.at > slot->at)
                slot = &v;
        }
        *slot = Voice{c.clip, 0, c.gain};
        ++taken;
    }

    std::memset(out, 0, size_t(n) * stride);
    int sounding = 0;
    for (Voice &v : m_voices) {
        if (!v.clip)
            continue;
        const uint32_t count = std::min(n, v.clip->frames - v.at);
        const float *src = v.clip->samples.data() + size_t(v.at) * 2;
        for (uint32_t i = 0; i < count * 2; ++i)
            out[i] += src[i] * v.gain;
        v.at += count;
        if (v.at >= v.clip->frames)
            v.clip = nullptr;
        else
            ++sounding;
    }
    for (uint32_t i = 0; i < n * 2; ++i)
        out[i] = std::clamp(out[i], -1.0f, 1.0f);

    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = int32_t(stride);
    buf->datas[0].chunk->size = n * stride;
    pw_stream_queue_buffer(m_stream, b);

    // Published before the tail, so the loop thread never sees the command
    // taken and the voice not yet counted.
    m_sounding.store(sounding, std::memory_order_release);
    if (taken)
        m_taken.fetch_add(taken, std::memory_order_acq_rel);
    m_tail.store(tail, std::memory_order_release);

    // Two quiet cycles (the last sound's end has gone out): ask the loop
    // thread to make the stream inactive.
    if (taken > 0 || sounding > 0) {
        m_quietCycles = 0;
        m_deactivating = false;
    } else if (tail == m_head.load(std::memory_order_acquire) && ++m_quietCycles >= 2 && !m_deactivating) {
        m_deactivating = true;
        pw_loop_invoke(pw_thread_loop_get_loop(m_loop), &PipeWireSoundBackend::onDeactivate, 0, nullptr, 0, false, this);
    }
}

// The loop thread, holding the loop's lock.
int PipeWireSoundBackend::onDeactivate(spa_loop *, bool, uint32_t, const void *, size_t, void *userData)
{
    auto *self = static_cast<PipeWireSoundBackend *>(userData);
    // Not if play() queued a sound since, or a voice started meanwhile.
    const uint32_t tail = self->m_tail.load(std::memory_order_acquire);
    if (tail != self->m_head.load(std::memory_order_acquire) || self->m_sounding.load(std::memory_order_acquire) > 0)
        return 0;
    if (self->m_active) {
        pw_stream_set_active(self->m_stream, false);
        self->m_active = false;
    }
    return 0;
}

} // namespace ticktock::themes
