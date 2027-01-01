// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// FeedbackSounds' native PipeWire backend (soundbackend.h): one stream for the
// process, "Tick-Tock sounds" with media.role Event, mixed on PipeWire's
// real-time thread.
//
// - Sounds are decoded once to 48 kHz float stereo and never freed while the
//   process runs (a theme's sounds are a few hundred kilobytes).
// - play() hands the sound to the mixer (soundmixer.h) and wakes the stream.
//   The real-time callback mixes up to SoundMixer::MaxVoices sounds at once.
// - The stream asks for no latency of its own, so it follows the session's
//   quantum, and its delay is at most that quantum, as QSoundEffect's was
//   (the maintainer's decision of 2026-11-30: the shell never asks for a
//   smaller quantum).
// - It goes inactive a second after the last sound (SoundMixer::HoldFrames):
//   at rest it is not scheduled, costs nothing and cannot underrun. Not sooner:
//   turning it on again for each tick makes some of them late.

// - When the sound server goes away (it restarts, or crashes) the stream is
//   gone with it: the next sound connects again. Nothing polls meanwhile,
//   unless a loop is playing: then it tries once a second until it is back.
// - Loops (SoundLoops, the Table's ambiance) play in the same stream. While
//   one plays the stream stays on and wakes once a cycle (about 47 times a
//   second at 1024 frames); once its volume is 0 the stream rests as above.

#pragma once

#include "soundbackend.h"
#include "soundmixer.h"

#include <QElapsedTimer>
#include <QHash>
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

class PipeWireSoundBackend : public QObject, public SoundBackend, public SoundLoops, public SoundLoopPitch
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TickTockSoundBackend_iid)
    Q_INTERFACES(ticktock::themes::SoundBackend ticktock::themes::SoundLoops ticktock::themes::SoundLoopPitch)

public:
    PipeWireSoundBackend();
    ~PipeWireSoundBackend() override;

    QString name() const override;
    bool isAvailable() override;
    int load(const QString &fileOrUrl, QString *error) override;
    bool play(int sound, float volume) override;
    void stopAll() override;
    int startLoop(int sound) override;
    bool setLoopVolume(int loop, float volume) override;
    void stopLoop(int loop) override;
    void setLoopRate(int loop, float rate) override;

    /// For tests: a loaded sound's length in frames at 48 kHz (-1 if none).
    Q_INVOKABLE int frames(int sound) const;
    /// For tests: whether the stream is active (scheduled) now.
    Q_INVOKABLE bool streamActive() const;
    /// For tests: commands the real-time side has taken.
    Q_INVOKABLE int played() const;

private:
    struct Listeners;
    bool connectStream(); // both with the loop's lock held
    void disconnectStream();
    /// Connects again if the server went away (at most once a second), and
    /// turns the stream on. False while there is no server.
    bool wake();
    /// After the server went away: while a loop plays, tries again until it
    /// is back.
    void reconnectForLoops();
    static void onCoreError(void *data, uint32_t id, int seq, int res, const char *message);
    void process();
    static void onProcess(void *data);
    static int onDeactivate(::spa_loop *loop, bool async, uint32_t seq, const void *data, size_t size, void *userData);

    pw_thread_loop *m_loop = nullptr;
    pw_context *m_context = nullptr;
    pw_core *m_core = nullptr;
    pw_stream *m_stream = nullptr;
    std::unique_ptr<Listeners> m_listeners;
    bool m_lost = false; // the server went away; under the loop's lock
    QElapsedTimer m_lastTry; // to reach a server that is not there
    bool m_tried = false;
    bool m_available = false;
    bool m_active = false; // under the loop's lock

    std::vector<std::unique_ptr<SoundMixer::Clip>> m_clips;
    QHash<QString, int> m_byFile;

    SoundMixer m_mixer;
    std::array<float, SoundMixer::MaxLoops> m_loopScale{}; // 3 dB down for a mono loop
    bool m_retrying = false;
    std::atomic<bool> m_deactivating{false}; // the real-time side asked for a pause, the loop thread has not answered yet
};

} // namespace ticktock::themes
