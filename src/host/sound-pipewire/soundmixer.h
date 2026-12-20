// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// What the PipeWire backend's stream plays, without PipeWire: sounds asked for
// on the application's thread, mixed on the real-time one, and loops (the
// Table's ambiance) beside them. Standard library only, so it is tested where
// there is no sound server (tests/sound_mixer_test.cpp).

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
    /// Loops at once (the Table's ambiance takes one).
    static constexpr int MaxLoops = 4;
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
        int channels = 2; // in the file it came from
    };

    // ---- the application's side ----
    /// Asks for `clip` (kept by the caller for as long as the mixer lives) at
    /// `nsec` of the monotonic clock. False when the real-time side is far
    /// behind: this one is dropped.
    bool play(const Clip *clip, float gain, int64_t nsec);
    /// Silences the sounds that play; loops go on.
    bool stopAll();

    /// Starts `clip` (kept by the caller while it loops) as a loop in a free
    /// slot, from its first frame, silent until setLoopGain() gives it a gain.
    /// Its last frame is followed by its first: no seam. The slot, or -1 when
    /// all are taken or the real-time side is far behind.
    int startLoop(const Clip *clip);
    /// The loop's gain (0 to 1). The real-time side moves to it over one
    /// cycle, so a change never clicks. At 0 the loop keeps its place and
    /// counts as quiet: the stream may rest.
    void setLoopGain(int loop, float gain);
    /// How fast the loop is read (0.25 to 4; 1 to start with), and so its
    /// pitch. Moved to over one cycle, as the gain. Never changed, every sample
    /// heard is the file's own; else it is a cubic through the four around.
    void setLoopRate(int loop, float rate);
    /// Ends the loop at once (set its gain to 0 first for a soft end) and
    /// frees its slot. False when the real-time side is far behind.
    bool stopLoop(int loop);
    /// A loop has a gain above 0, or is still on its way down to 0.
    bool loopsAudible() const;

    // ---- the real-time side: no locks, no allocation, no logging ----
    /// Fills `frames` of stereo. Sounds asked for since the last call start
    /// here: the first at once, the others as long after it as they were
    /// asked for, so two ticks in one long cycle stay two. After a wait longer
    /// than a cycle (the output had to wake up) a sound asked for again since
    /// is left out: the newest tick is heard, not all of them at once.
    void mix(float *out, uint32_t frames);

    // ---- either side ----
    /// Nothing plays, nothing waits, no loop has a gain, and it has been so
    /// for HoldFrames.
    bool resting() const;
    /// The sounds the real-time side has taken so far.
    int taken() const;

private:
    enum class Kind : uint8_t { Play, StopAll, LoopStart, LoopStop };
    struct Command {
        Kind kind = Kind::StopAll;
        const Clip *clip = nullptr;
        float gain = 0;
        int64_t nsec = 0;
        int loop = -1;
    };
    struct Loop {
        const Clip *clip = nullptr;
        uint32_t at = 0;
        float gain = 0; // reached at the end of the last cycle
        float rate = 1; // likewise
        double part = 0; // how far past frame `at` it is (0 at rate 1)
    };
    struct Voice {
        const Clip *clip = nullptr;
        uint32_t at = 0;
        float gain = 0;
        uint32_t delay = 0; // frames until it starts
    };
    bool push(const Command &command);
    bool pushLocked(const Command &command); // with m_produce held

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

    // Loops: slots handed out on the application's side (under m_produce),
    // started and stopped through the ring, their gains read each cycle.
    std::array<bool, MaxLoops> m_loopTaken{};
    std::array<std::atomic<float>, MaxLoops> m_loopGain{};
    std::array<std::atomic<float>, MaxLoops> m_loopRate{};
    std::array<Loop, MaxLoops> m_loops; // mix() only
    std::atomic<bool> m_loopsSounding{false}; // written by mix()
};

} // namespace ticktock::themes
