// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "soundmixer.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ticktock::themes
{

bool SoundMixer::push(const Command &command)
{
    const std::lock_guard locker(m_produce);
    return pushLocked(command);
}

bool SoundMixer::pushLocked(const Command &command)
{
    const uint32_t head = m_head.load(std::memory_order_relaxed);
    if (head - m_tail.load(std::memory_order_acquire) >= RingSize)
        return false;
    m_ring[head % RingSize] = command;
    m_head.store(head + 1, std::memory_order_release);
    return true;
}

bool SoundMixer::play(const Clip *clip, float gain, int64_t nsec)
{
    return clip && push({Kind::Play, clip, std::clamp(gain, 0.0f, 1.0f), nsec});
}

bool SoundMixer::stopAll()
{
    return push({Kind::StopAll});
}

int SoundMixer::startLoop(const Clip *clip)
{
    if (!clip || clip->frames == 0)
        return -1;
    const std::lock_guard locker(m_produce);
    for (int i = 0; i < MaxLoops; ++i) {
        if (m_loopTaken[size_t(i)])
            continue;
        m_loopGain[size_t(i)].store(0);
        m_loopRate[size_t(i)].store(1);
        if (!pushLocked({Kind::LoopStart, clip, 0, 0, i}))
            return -1;
        m_loopTaken[size_t(i)] = true;
        return i;
    }
    return -1;
}

void SoundMixer::setLoopGain(int loop, float gain)
{
    if (loop >= 0 && loop < MaxLoops)
        m_loopGain[size_t(loop)].store(std::isfinite(gain) ? std::clamp(gain, 0.0f, 1.0f) : 0.0f);
}

void SoundMixer::setLoopRate(int loop, float rate)
{
    if (loop >= 0 && loop < MaxLoops && std::isfinite(rate))
        m_loopRate[size_t(loop)].store(std::clamp(rate, 0.25f, 4.0f));
}

bool SoundMixer::stopLoop(int loop)
{
    if (loop < 0 || loop >= MaxLoops)
        return false;
    const std::lock_guard locker(m_produce);
    if (!m_loopTaken[size_t(loop)])
        return true;
    m_loopGain[size_t(loop)].store(0);
    if (!pushLocked({Kind::LoopStop, nullptr, 0, 0, loop}))
        return false;
    m_loopTaken[size_t(loop)] = false;
    return true;
}

bool SoundMixer::loopsAudible() const
{
    for (const std::atomic<float> &gain : m_loopGain) {
        if (gain.load() > 0)
            return true;
    }
    return m_loopsSounding.load(std::memory_order_acquire);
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
    int64_t newest = 0;
    for (uint32_t i = head; i != tail; --i) {
        if (command(i - 1).kind == Kind::Play) {
            newest = command(i - 1).nsec;
            break;
        }
    }
    const auto leftOut = [&](uint32_t i) {
        const Command &c = command(i);
        if (newest - c.nsec <= cycle)
            return false;
        if (newest - c.nsec > StaleNsec)
            return true;
        for (uint32_t later = i + 1; later != head; ++later) {
            if (command(later).kind == Kind::Play && command(later).clip == c.clip)
                return true;
        }
        return false;
    };

    // New sounds: each takes a free voice, or the one furthest along.
    int taken = 0;
    int64_t first = 0;
    for (; tail != head; ++tail) {
        const Command &c = command(tail);
        if (c.kind == Kind::StopAll) {
            for (Voice &v : m_voices)
                v.clip = nullptr;
            continue;
        }
        if (c.kind == Kind::LoopStart) {
            m_loops[size_t(c.loop)] = Loop{c.clip};
            continue;
        }
        if (c.kind == Kind::LoopStop) {
            m_loops[size_t(c.loop)] = Loop{};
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
    // Loops: the last frame is followed by the first. The gain moves to the
    // one asked for over this cycle; at 0 a loop holds its place.
    bool looping = false;
    for (size_t l = 0; l < m_loops.size(); ++l) {
        Loop &loop = m_loops[l];
        const float to = m_loopGain[l].load(std::memory_order_relaxed);
        const float rate = m_loopRate[l].load(std::memory_order_relaxed);
        if (!loop.clip || (loop.gain <= 0 && to <= 0)) {
            loop.rate = rate > 0 ? rate : 1; // silent: the next sound starts at its own pitch
            continue;
        }
        looping = true;
        const float step = (to - loop.gain) / float(frames);
        const float *src = loop.clip->samples.data();
        if (loop.rate != 1 || rate != 1 || loop.part != 0) {
            // At another pitch: a cubic (Catmull-Rom) through the four frames
            // around the place, which goes round the seam as the loop does.
            const uint32_t n = loop.clip->frames;
            const double rateStep = (double(rate) - double(loop.rate)) / frames;
            double speed = loop.rate;
            for (uint32_t i = 0; i < frames; ++i) {
                const float g = loop.gain + step * float(i + 1);
                const size_t i0 = size_t((loop.at + n - 1) % n) * 2;
                const size_t i1 = size_t(loop.at) * 2;
                const size_t i2 = size_t((loop.at + 1) % n) * 2;
                const size_t i3 = size_t((loop.at + 2) % n) * 2;
                const float x = float(loop.part);
                for (size_t c = 0; c < 2; ++c) {
                    const float a = src[i0 + c], b = src[i1 + c], d = src[i2 + c], e = src[i3 + c];
                    out[i * 2 + c] += g * (b + 0.5f * x * (d - a + x * (2 * a - 5 * b + 4 * d - e + x * (3 * (b - d) + e - a))));
                }
                speed += rateStep;
                loop.part += speed;
                const double whole = std::floor(loop.part);
                loop.part -= whole;
                loop.at = uint32_t((loop.at + uint64_t(whole)) % n);
            }
            loop.rate = rate;
            loop.gain = to;
            continue;
        }
        for (uint32_t i = 0; i < frames; ++i) {
            const float g = loop.gain + step * float(i + 1);
            out[i * 2] += src[size_t(loop.at) * 2] * g;
            out[i * 2 + 1] += src[size_t(loop.at) * 2 + 1] * g;
            if (++loop.at >= loop.clip->frames)
                loop.at = 0;
        }
        loop.gain = to;
    }
    m_loopsSounding.store(looping, std::memory_order_release);
    sounding = sounding || looping;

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
    return tail == m_head.load(std::memory_order_acquire) && m_quiet.load(std::memory_order_acquire) >= HoldFrames && !loopsAudible();
}

int SoundMixer::taken() const
{
    return m_taken.load(std::memory_order_acquire);
}

} // namespace ticktock::themes
