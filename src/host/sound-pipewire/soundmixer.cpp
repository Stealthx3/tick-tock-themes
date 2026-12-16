// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "soundmixer.h"

#include <algorithm>
#include <cstring>

namespace ticktock::themes
{

bool SoundMixer::push(const Command &command)
{
    const std::lock_guard locker(m_produce);
    const uint32_t head = m_head.load(std::memory_order_relaxed);
    if (head - m_tail.load(std::memory_order_acquire) >= RingSize)
        return false;
    m_ring[head % RingSize] = command;
    m_head.store(head + 1, std::memory_order_release);
    return true;
}

bool SoundMixer::play(const Clip *clip, float gain, int64_t nsec)
{
    return clip && push({clip, std::clamp(gain, 0.0f, 1.0f), nsec});
}

bool SoundMixer::stopAll()
{
    return push({});
}

void SoundMixer::mix(float *out, uint32_t frames)
{
    const uint32_t head = m_head.load(std::memory_order_acquire);
    uint32_t tail = m_tail.load(std::memory_order_relaxed);
    const auto command = [this](uint32_t i) -> const Command & {
        return m_ring[i % RingSize];
    };
    const auto inFrames = [](int64_t nsec) {
        return (uint64_t(std::max<int64_t>(0, nsec)) * Rate + 500000000) / 1000000000;
    };
    // The newest decides which still count: those of the last cycle's length,
    // and older ones that were not asked for again.
    const int64_t cycle = int64_t(frames) * 1000000000 / Rate;
    const int64_t newest = tail != head ? command(head - 1).nsec : 0;
    const auto leftOut = [&](uint32_t i) {
        const Command &c = command(i);
        if (newest - c.nsec <= cycle)
            return false;
        if (newest - c.nsec > StaleNsec)
            return true;
        for (uint32_t later = i + 1; later != head; ++later) {
            if (command(later).clip == c.clip)
                return true;
        }
        return false;
    };

    // New sounds: each takes a free voice, or the one furthest along.
    int taken = 0;
    int64_t first = 0;
    for (; tail != head; ++tail) {
        const Command &c = command(tail);
        if (!c.clip) {
            for (Voice &v : m_voices)
                v.clip = nullptr;
            continue;
        }
        if (taken++ == 0)
            first = std::max(c.nsec, newest - cycle);
        if (leftOut(tail))
            continue;
        uint64_t start = m_frame + inFrames(c.nsec - first);
        if (c.clip == m_last.clip)
            start = std::max(start, m_lastStart + std::min<uint64_t>(ApartFrames, inFrames(c.nsec - m_last.nsec)));
        m_last = c;
        m_lastStart = start;
        Voice *slot = &m_voices[0];
        for (Voice &v : m_voices) {
            if (!v.clip) {
                slot = &v;
                break;
            }
            if (v.at > slot->at)
                slot = &v;
        }
        *slot = Voice{c.clip, 0, c.gain, uint32_t(start - m_frame)};
    }

    std::memset(out, 0, size_t(frames) * 2 * sizeof(float));
    bool sounding = false;
    for (Voice &v : m_voices) {
        if (!v.clip)
            continue;
        sounding = true;
        if (v.delay >= frames) {
            v.delay -= frames;
            continue;
        }
        const uint32_t count = std::min(frames - v.delay, v.clip->frames - v.at);
        const float *src = v.clip->samples.data() + size_t(v.at) * 2;
        float *dst = out + size_t(v.delay) * 2;
        for (uint32_t i = 0; i < count * 2; ++i)
            dst[i] += src[i] * v.gain;
        v.at += count;
        v.delay = 0;
        if (v.at >= v.clip->frames)
            v.clip = nullptr;
    }
    if (sounding) {
        for (uint32_t i = 0; i < frames * 2; ++i)
            out[i] = std::clamp(out[i], -1.0f, 1.0f);
    }
    m_frame += frames;

    // Published before the tail, so resting() never sees a command taken and
    // its sound not yet counted.
    const bool asked = tail != m_tail.load(std::memory_order_relaxed);
    const uint32_t quiet = m_quiet.load(std::memory_order_relaxed);
    m_quiet.store(sounding || asked ? 0 : std::min(HoldFrames, quiet + std::min(frames, HoldFrames)), std::memory_order_release);
    if (taken)
        m_taken.fetch_add(taken, std::memory_order_acq_rel);
    m_tail.store(tail, std::memory_order_release);
}

bool SoundMixer::resting() const
{
    const uint32_t tail = m_tail.load(std::memory_order_acquire);
    return tail == m_head.load(std::memory_order_acquire) && m_quiet.load(std::memory_order_acquire) >= HoldFrames;
}

int SoundMixer::taken() const
{
    return m_taken.load(std::memory_order_acquire);
}

} // namespace ticktock::themes
