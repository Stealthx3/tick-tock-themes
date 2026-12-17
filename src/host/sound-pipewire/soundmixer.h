// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// What the PipeWire backend's stream plays, without PipeWire: sounds asked for
// on the application's thread, mixed on the real-time one. Standard library
// only, so it is tested where there is no sound server
// (tests/sound_mixer_test.cpp).

#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace ticktock::themes
{

class SoundMixer
{
public:
    static constexpr int Rate = 48000;
    static constexpr int MaxVoices = 16;
    /// How long it stays quiet before the stream may be turned off: longer
    /// than the pause between a slowing reel's ticks. Turning the stream on
    /// for each loses none, but some then come up to three cycles later, and
    /// asking for one held the GUI thread up to 2.8 ms (2026-12-16).
    static constexpr uint32_t HoldFrames = Rate;
    /// One sound again and again never starts closer than this to the last,
    /// unless it was asked for so: cycles would push two ticks together.
    static constexpr uint32_t ApartFrames = Rate * 15 / 1000;
    /// Older than this next to a newer one, a sound is no answer any more.
    static constexpr int64_t StaleNsec = 1000000000;

    struct Clip {
        std::vector<float> samples; // stereo, interleaved
        uint32_t frames = 0;
    };

    // ---- the application's side ----
    /// Asks for `clip` (kept by the caller for as long as the mixer lives) at
    /// `nsec` of the monotonic clock. False when the real-time side is far
    /// behind: this one is dropped.
    bool play(const Clip *clip, float gain, int64_t nsec);
    /// Silences what plays.
    bool stopAll();

    // ---- the real-time side: no locks, no allocation, no logging ----
    /// Fills `frames` of stereo. Sounds asked for since the last call start
    /// here: the first at once, the others as long after it as they were
    /// asked for, so two ticks in one long cycle stay two. After a wait longer
    /// than a cycle (the output had to wake up) a sound asked for again since
    /// is left out: the newest tick is heard, not all of them at once.
    void mix(float *out, uint32_t frames);

    // ---- either side ----
    /// Nothing plays, nothing waits, and it has been so for HoldFrames.
    bool resting() const;
    /// The sounds the real-time side has taken so far.
    int taken() const;

private:
    struct Command {
        const Clip *clip = nullptr; // null: silence everything
        float gain = 0;
        int64_t nsec = 0;
    };
    struct Voice {
        const Clip *clip = nullptr;
        uint32_t at = 0;
        float gain = 0;
        uint32_t delay = 0; // frames until it starts
    };
    bool push(const Command &command);

    // A ring with one producer at a time (m_produce) and one consumer, mix().
    static constexpr uint32_t RingSize = 64;
    std::array<Command, RingSize> m_ring;
    std::atomic<uint32_t> m_head{0}; // written by push()
    std::atomic<uint32_t> m_tail{0}; // written by mix()
    std::mutex m_produce;

    // mix() only.
    std::array<Voice, MaxVoices> m_voices;
    uint64_t m_frame = 0; // of the cycle's start
    Command m_last; // the last sound started, and the frame it starts at
    uint64_t m_lastStart = 0;
    std::atomic<uint32_t> m_quiet{HoldFrames}; // frames since the last sound ended
    std::atomic<int> m_taken{0};
};

} // namespace ticktock::themes
