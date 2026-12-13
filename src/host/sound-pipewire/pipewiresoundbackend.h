// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// FeedbackSounds' native PipeWire backend (soundbackend.h): one stream for the
// process, "Tick-Tock sounds" with media.role Event, mixed on PipeWire's
// real-time thread.
//
// - Sounds are decoded once to 48 kHz float stereo and never freed while the
//   process runs (a theme's sounds are a few hundred kilobytes).
// - play() queues a command (a lock-free ring) and wakes the stream. The
//   real-time callback mixes up to MaxVoices sounds at once.
// - The stream asks for no latency of its own, so it follows the session's
//   quantum, and its delay is at most that quantum, as QSoundEffect's was
//   (the maintainer's decision of 2026-11-30: the shell never asks for a
//   smaller quantum).
// - It is inactive between sounds, so it is not scheduled, cannot underrun,
//   and a capture of it hears nothing between sounds.

#pragma once

#include "soundbackend.h"

#include <QHash>
#include <QMutex>
#include <QObject>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

struct pw_thread_loop;
struct pw_context;
struct pw_core;
struct pw_stream;
struct spa_loop;

namespace ticktock::themes
{

class PipeWireSoundBackend : public QObject, public SoundBackend
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TickTockSoundBackend_iid)
    Q_INTERFACES(ticktock::themes::SoundBackend)

public:
    PipeWireSoundBackend();
    ~PipeWireSoundBackend() override;

    QString name() const override;
    bool isAvailable() override;
    int load(const QString &fileOrUrl, QString *error) override;
    bool play(int sound, float volume) override;
    void stopAll() override;

    /// For tests: a loaded sound's length in frames at 48 kHz (-1 if none).
    Q_INVOKABLE int frames(int sound) const;
    /// For tests: whether the stream is active (scheduled) now.
    Q_INVOKABLE bool streamActive() const;
    /// For tests: commands the real-time side has taken.
    Q_INVOKABLE int played() const;

    static constexpr int MaxVoices = 16;

private:
    struct Clip {
        std::vector<float> samples; // stereo, interleaved
        uint32_t frames = 0;
    };
    struct Command {
        const Clip *clip = nullptr; // null: stop all
        float gain = 0;
    };
    struct Voice {
        const Clip *clip = nullptr;
        uint32_t at = 0;
        float gain = 0;
    };

    bool connectStream();
    void process();
    static void onProcess(void *data);
    static int onDeactivate(::spa_loop *loop, bool async, uint32_t seq, const void *data, size_t size, void *userData);

    pw_thread_loop *m_loop = nullptr;
    pw_context *m_context = nullptr;
    pw_core *m_core = nullptr;
    pw_stream *m_stream = nullptr;
    bool m_tried = false;
    bool m_available = false;
    bool m_active = false; // under the loop's lock

    std::vector<std::unique_ptr<Clip>> m_clips;
    QHash<QString, int> m_byFile;

    // App thread to real-time thread: a single-producer ring (play() holds
    // m_produce), the real-time callback the only consumer.
    static constexpr uint32_t RingSize = 64;
    std::array<Command, RingSize> m_ring;
    std::atomic<uint32_t> m_head{0}; // written by play()
    std::atomic<uint32_t> m_tail{0}; // written by the real-time callback
    QMutex m_produce;

    // Real-time side only.
    std::array<Voice, MaxVoices> m_voices;
    uint32_t m_quietCycles = 0;
    bool m_deactivating = false;
    // Read by the loop thread to decide whether to deactivate.
    std::atomic<int> m_sounding{0};
    std::atomic<int> m_taken{0};
};

} // namespace ticktock::themes
