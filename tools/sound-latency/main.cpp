// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Check first (plan section 9, "Feedback-sound latency"): the delay from an
// event to its feedback sound, with Qt Multimedia (QSoundEffect) and with a
// PipeWire stream driven directly.
//
// How it measures: a PipeWire capture stream listens on the monitor of the
// default sink. For each trial the program notes the monotonic time of the
// "event" (just before it asks a backend to play a click), and the capture
// side notes when the click's first non-silent sample shows up. The difference,
// corrected for where in the captured buffer the sample sits, is the delay
// from the event to the sound leaving the PipeWire graph for the device. A real
// device adds its own output latency on top (ALSA period plus the DAC); that
// part needs real hardware (see docs/status.md).
//
// Usage: ticktock-sound-latency <qt|backend|pipewire> [trials] [quantum]
//   backend: FeedbackSounds' sound backend plugin (soundbackend.h), the one
//   TICKTOCK_SOUND_PLUGIN names (the native PipeWire stream "Tick-Tock
//   sounds"). Also reports how long play() holds the calling (GUI) thread.
//   quantum: the PipeWire node.latency the direct stream asks for (frames at
//   48 kHz), default 256. Qt's stream picks its own.

#include "soundbackend.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QPluginLoader>
#include <QSoundEffect>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

namespace
{
constexpr int Rate = 48000;
constexpr float Threshold = 0.25f; // the click is a full-scale square burst

double nowMs()
{
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

// ---- the click: 10 ms of a 1 kHz square wave at 0.8, starting at sample 0 ----
std::vector<int16_t> clickSamples()
{
    std::vector<int16_t> s(Rate / 100);
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = ((i / 24) % 2 ? -1 : 1) * int16_t(0.8 * 32767);
    return s;
}

void writeWav(const std::string &path, const std::vector<int16_t> &s)
{
    std::ofstream f(path, std::ios::binary);
    auto u32 = [&](uint32_t v) { f.write(reinterpret_cast<const char *>(&v), 4); };
    auto u16 = [&](uint16_t v) { f.write(reinterpret_cast<const char *>(&v), 2); };
    const uint32_t bytes = uint32_t(s.size() * 2);
    f.write("RIFF", 4); u32(36 + bytes); f.write("WAVEfmt ", 8);
    u32(16); u16(1); u16(1); u32(Rate); u32(Rate * 2); u16(2); u16(16);
    f.write("data", 4); u32(bytes);
    f.write(reinterpret_cast<const char *>(s.data()), bytes);
}

// ---- shared state between the event side and the capture side ----
std::atomic<double> g_eventAt{0}; // 0: no trial running
std::atomic<double> g_heardAt{0};

// ---- capture on the default sink's monitor ----
struct Capture {
    pw_stream *stream = nullptr;
    spa_hook listener{};
};

void onCaptureProcess(void *data)
{
    auto *c = static_cast<Capture *>(data);
    pw_buffer *b = pw_stream_dequeue_buffer(c->stream);
    if (!b)
        return;
    const double at = nowMs();
    spa_buffer *buf = b->buffer;
    if (buf->datas[0].data && g_eventAt.load() > 0 && g_heardAt.load() == 0) {
        const auto *samples = static_cast<const float *>(buf->datas[0].data) + buf->datas[0].chunk->offset / sizeof(float);
        const uint32_t n = buf->datas[0].chunk->size / sizeof(float); // mono F32
        for (uint32_t i = 0; i < n; ++i) {
            if (std::fabs(samples[i]) > Threshold) {
                // The callback runs once the whole buffer is captured, so
                // sample i left the graph (n - i) frames before now.
                g_heardAt = at - (n - i) * 1000.0 / Rate;
                break;
            }
        }
    }
    pw_stream_queue_buffer(c->stream, b);
}

const pw_stream_events captureEvents = [] {
    pw_stream_events e{};
    e.version = PW_VERSION_STREAM_EVENTS;
    e.process = onCaptureProcess;
    return e;
}();

// ---- direct PipeWire playback: an open stream that writes the click on demand ----
struct Player {
    pw_stream *stream = nullptr;
    spa_hook listener{};
    std::vector<int16_t> click;
    std::atomic<bool> pending{false};
    size_t pos = 0;
    bool playing = false;
};

void onPlayProcess(void *data)
{
    auto *p = static_cast<Player *>(data);
    pw_buffer *b = pw_stream_dequeue_buffer(p->stream);
    if (!b)
        return;
    spa_buffer *buf = b->buffer;
    auto *dst = static_cast<int16_t *>(buf->datas[0].data);
    if (!dst)
        return;
    uint32_t frames = buf->datas[0].maxsize / sizeof(int16_t);
    if (b->requested)
        frames = std::min<uint32_t>(frames, b->requested);
    if (p->pending.exchange(false)) {
        p->playing = true;
        p->pos = 0;
    }
    for (uint32_t i = 0; i < frames; ++i) {
        dst[i] = (p->playing && p->pos < p->click.size()) ? p->click[p->pos++] : 0;
    }
    if (p->pos >= p->click.size())
        p->playing = false;
    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = sizeof(int16_t);
    buf->datas[0].chunk->size = frames * sizeof(int16_t);
    pw_stream_queue_buffer(p->stream, b);
}

const pw_stream_events playEvents = [] {
    pw_stream_events e{};
    e.version = PW_VERSION_STREAM_EVENTS;
    e.process = onPlayProcess;
    return e;
}();

const spa_pod *audioFormat(spa_pod_builder *builder, spa_audio_format fmt)
{
    spa_audio_info_raw info{};
    info.format = fmt;
    info.rate = Rate;
    info.channels = 1;
    return spa_format_audio_raw_build(builder, SPA_PARAM_EnumFormat, &info);
}

void report(const char *backend, std::vector<double> v, const char *quantum)
{
    if (v.empty()) {
        std::printf("%s: no click was heard\n", backend);
        return;
    }
    std::sort(v.begin(), v.end());
    auto pct = [&](double p) { return v[std::min(v.size() - 1, size_t(p * (v.size() - 1) + 0.5))]; };
    double sum = 0;
    for (double x : v)
        sum += x;
    std::printf("RESULT backend=%s quantum=%s trials=%zu min=%.1f median=%.1f mean=%.1f p95=%.1f max=%.1f ms\n", backend, quantum, v.size(), v.front(),
                pct(0.5), sum / v.size(), pct(0.95), v.back());
}
} // namespace

int main(int argc, char **argv)
{
    pw_init(&argc, &argv);
    QCoreApplication app(argc, argv);
    const QString backend = argc > 1 ? QString::fromLatin1(argv[1]) : QStringLiteral("qt");
    const int trials = argc > 2 ? std::atoi(argv[2]) : 40;
    const char *quantum = argc > 3 ? argv[3] : "256";

    pw_thread_loop *loop = pw_thread_loop_new("latency", nullptr);
    pw_thread_loop_start(loop);
    pw_thread_loop_lock(loop);

    // Capture: the monitor of the default sink, small quantum so the capture
    // side adds as little as it can to what is measured.
    Capture capture;
    capture.stream = pw_stream_new_simple(pw_thread_loop_get_loop(loop), "tt-latency-capture",
                                          pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Capture", PW_KEY_MEDIA_ROLE,
                                                            "Production", PW_KEY_STREAM_CAPTURE_SINK, "true", PW_KEY_NODE_LATENCY, "64/48000", nullptr),
                                          &captureEvents, &capture);
    uint8_t cbuf[1024];
    spa_pod_builder cb = SPA_POD_BUILDER_INIT(cbuf, sizeof(cbuf));
    const spa_pod *cparams[1] = {audioFormat(&cb, SPA_AUDIO_FORMAT_F32)};
    pw_stream_connect(capture.stream, PW_DIRECTION_INPUT, PW_ID_ANY,
                      pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS), cparams, 1);

    Player player;
    player.click = clickSamples();
    if (backend == QLatin1String("pipewire")) {
        char latency[32];
        std::snprintf(latency, sizeof latency, "%s/48000", quantum);
        player.stream = pw_stream_new_simple(pw_thread_loop_get_loop(loop), "tt-latency-play",
                                             pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback", PW_KEY_MEDIA_ROLE,
                                                               "Event", PW_KEY_NODE_LATENCY, latency, nullptr),
                                             &playEvents, &player);
        uint8_t pbuf[1024];
        spa_pod_builder pb = SPA_POD_BUILDER_INIT(pbuf, sizeof(pbuf));
        const spa_pod *pparams[1] = {audioFormat(&pb, SPA_AUDIO_FORMAT_S16)};
        pw_stream_connect(player.stream, PW_DIRECTION_OUTPUT, PW_ID_ANY,
                          pw_stream_flags(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS), pparams, 1);
    }
    pw_thread_loop_unlock(loop);

    QTemporaryDir dir;
    const std::string wav = dir.filePath(QStringLiteral("click.wav")).toStdString();
    writeWav(wav, player.click);
    QSoundEffect effect;
    effect.setSource(QUrl::fromLocalFile(QString::fromStdString(wav)));
    effect.setVolume(1.0);
    ticktock::themes::SoundBackend *soundBackend = nullptr;
    int backendSound = -1;
    std::vector<double> blocked; // ms spent inside the backend's play()
    if (backend == QLatin1String("backend")) {
        QPluginLoader loader(qEnvironmentVariable("TICKTOCK_SOUND_PLUGIN"));
        soundBackend = qobject_cast<ticktock::themes::SoundBackend *>(loader.instance());
        QString error;
        if (!soundBackend || !soundBackend->isAvailable() || (backendSound = soundBackend->load(QString::fromStdString(wav), &error)) < 0) {
            std::printf("no sound backend: %s %s\n", qPrintable(loader.errorString()), qPrintable(error));
            return 1;
        }
    }

    std::vector<double> results;
    int done = 0;
    int warmup = 3; // let both streams settle; not counted
    QTimer timer;
    timer.setInterval(250);
    QObject::connect(&timer, &QTimer::timeout, [&] {
        // Collect the previous trial.
        if (g_eventAt.load() > 0) {
            const double heard = g_heardAt.load();
            if (heard > 0 && warmup < 0)
                results.push_back(heard - g_eventAt.load());
            else if (heard <= 0 && warmup < 0)
                std::printf("trial %d: not heard within 250 ms\n", done);
            g_eventAt = 0;
            if (warmup < 0 && ++done >= trials) {
                report(backend == QLatin1String("pipewire") ? "pipewire-stream" : soundBackend ? "sound-backend" : "qt-qsoundeffect", results,
                       backend == QLatin1String("pipewire") ? quantum : "session");
                if (!blocked.empty())
                    report("sound-backend-play-call", blocked, "caller thread");
                QCoreApplication::quit();
                return;
            }
        }
        --warmup;
        // Start the next one: the "event".
        g_heardAt = 0;
        if (backend == QLatin1String("pipewire")) {
            g_eventAt = nowMs();
            player.pending = true;
        } else if (soundBackend) {
            g_eventAt = nowMs();
            QElapsedTimer call;
            call.start();
            if (!soundBackend->play(backendSound, 1.0f))
                std::printf("the sound backend did not play\n");
            if (warmup < 0)
                blocked.push_back(call.nsecsElapsed() / 1e6);
        } else {
            if (effect.status() != QSoundEffect::Ready) {
                std::printf("QSoundEffect status %d, waiting\n", int(effect.status()));
                return;
            }
            g_eventAt = nowMs();
            effect.play();
        }
    });
    timer.start();
    const int rc = app.exec();

    pw_thread_loop_lock(loop);
    pw_stream_destroy(capture.stream);
    if (player.stream)
        pw_stream_destroy(player.stream);
    pw_thread_loop_unlock(loop);
    pw_thread_loop_stop(loop);
    pw_thread_loop_destroy(loop);
    pw_deinit();
    return rc;
}
