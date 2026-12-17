// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The PipeWire backend's mixer (src/host/sound-pipewire/soundmixer.h) with a
// clock of the test's own: no sound server, no waiting, so it says the same on
// a slow machine.

#include "soundmixer.h"

#include <QTest>

#include <cmath>
#include <vector>

using ticktock::themes::SoundMixer;

namespace
{
constexpr int64_t Ms = 1000000;

SoundMixer::Clip tone(uint32_t frames, float level = 0.5f)
{
    SoundMixer::Clip clip;
    clip.frames = frames;
    for (uint32_t i = 0; i < frames; ++i) {
        const float v = level * std::cos(float(i) * 0.2f);
        clip.samples.push_back(v);
        clip.samples.push_back(v);
    }
    return clip;
}

/// A graph that calls the mixer once per cycle, as PipeWire does.
struct Graph {
    SoundMixer mixer;
    uint32_t quantum;
    std::vector<float> heard; // one channel
    int timesOff = 0; // how often the stream would have been turned off
    bool on = false;

    int64_t now() const { return int64_t(heard.size()) * 1000000000 / SoundMixer::Rate; }
    void cycle()
    {
        std::vector<float> out(size_t(quantum) * 2);
        mixer.mix(out.data(), quantum);
        for (uint32_t i = 0; i < quantum; ++i)
            heard.push_back(out[i * 2]);
        if (on && mixer.resting()) {
            on = false;
            ++timesOff;
        }
    }
    void until(int64_t nsec)
    {
        while (now() < nsec)
            cycle();
    }
    bool play(const SoundMixer::Clip &clip, int64_t nsec, float gain = 1)
    {
        on = true;
        return mixer.play(&clip, gain, nsec);
    }
};
} // namespace

class SoundMixerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void aSlowingReelKeepsTheStreamOn_data()
    {
        QTest::addColumn<int>("quantum");
        QTest::newRow("a call") << 256;
        QTest::newRow("the usual") << 1024;
        QTest::newRow("the longest") << 2048;
    }
    // Ticks 60 ms apart and then further and further, to 900 ms: the stream
    // is never turned off between two of them, every tick is heard whole, and
    // it goes off once after the last.
    void aSlowingReelKeepsTheStreamOn()
    {
        QFETCH(int, quantum);
        Graph g;
        g.quantum = uint32_t(quantum);
        const SoundMixer::Clip tick = tone(480); // 10 ms: two never overlap, wherever the cycles fall
        double at = 5;
        int asked = 0;
        for (double gap = 60; gap < 900; gap *= 1.3) {
            g.until(int64_t(at * Ms));
            QVERIFY(g.play(tick, int64_t(at * Ms)));
            ++asked;
            at += gap;
        }
        QCOMPARE(g.timesOff, 0);
        QVERIFY(!g.mixer.resting());
        g.until(g.now() + 2000 * Ms);
        QCOMPARE(g.timesOff, 1);
        QCOMPARE(g.mixer.taken(), asked);
        // What was heard: the tick, again and again, sample for sample.
        int whole = 0;
        for (size_t i = 0; i < g.heard.size(); ++i) {
            if (g.heard[i] == 0)
                continue;
            for (uint32_t k = 0; k < tick.frames; ++k)
                QCOMPARE(g.heard[i + k], tick.samples[k * 2]);
            ++whole;
            i += tick.frames - 1;
        }
        QCOMPARE(whole, asked);
    }

    // Asked for 30 ms apart but within one 43 ms cycle: heard 30 ms apart,
    // not as one tick twice as loud.
    void twoInOneCycleStayTwo()
    {
        Graph g;
        g.quantum = 2048;
        const SoundMixer::Clip tick = tone(960);
        QVERIFY(g.play(tick, 100 * Ms));
        QVERIFY(g.play(tick, 130 * Ms));
        g.cycle();
        g.cycle();
        QCOMPARE(g.heard[0], 0.5f); // the first at once
        QCOMPARE(g.heard[959], tick.samples[959 * 2]);
        QCOMPARE(g.heard[1439], 0.0f);
        QCOMPARE(g.heard[1440], 0.5f); // 30 ms
        QCOMPARE(g.heard[1440 + 959], tick.samples[959 * 2]); // over the cycle's end
        QCOMPARE(g.heard[1440 + 960], 0.0f);
    }

    // Ticks as a fast reel asks for them, 28 to 36 ms apart: wherever the
    // cycles fall, none lands on the one before, so none is louder.
    void fastTicksStayApart_data()
    {
        QTest::addColumn<int>("quantum");
        for (int q : {64, 256, 1024, 2048, 4096, 8192})
            QTest::addRow("%d", q) << q;
    }
    void fastTicksStayApart()
    {
        QFETCH(int, quantum);
        Graph g;
        g.quantum = uint32_t(quantum);
        const SoundMixer::Clip tick = tone(480);
        int64_t at = 3 * Ms;
        for (int i = 0; i < 200; ++i) {
            while (g.now() + int64_t(quantum) * 1000000000 / SoundMixer::Rate <= at)
                g.cycle();
            QVERIFY(g.play(tick, at));
            at += (28 + (i * 5) % 9) * Ms;
        }
        g.until(g.now() + 1000 * Ms);
        int heard = 0;
        for (size_t i = 0; i < g.heard.size(); ++i) {
            QVERIFY(std::abs(g.heard[i]) <= 0.5f);
            if (g.heard[i] == 0.5f && (i == 0 || g.heard[i - 1] == 0)) {
                ++heard;
                i += 479;
            }
        }
        QCOMPARE(heard, 200);
    }

    // The output had to wake up, or the server came back: what was asked for
    // in the meantime does not come out all at once.
    void afterAWaitTheNewestIsHeard()
    {
        Graph g;
        g.quantum = 1024;
        const SoundMixer::Clip tick = tone(480), chime = tone(960, 0.25f), old = tone(480, 0.125f);
        QVERIFY(g.play(old, 0)); // three seconds ago: no answer to anything now
        for (int i = 0; i < 10; ++i)
            QVERIFY(g.play(tick, 2400 * Ms + i * 30 * Ms));
        QVERIFY(g.play(chime, 2700 * Ms)); // the only one of its kind: it is heard
        g.cycle();
        g.cycle();
        QCOMPARE(g.mixer.taken(), 12);
        // The last tick, once, and the chime; nothing of the old one.
        QCOMPARE(g.heard[0], 0.5f);
        QCOMPARE(g.heard[479], tick.samples[479 * 2]);
        QCOMPARE(g.heard[480], 0.0f);
        QCOMPARE(g.heard[1024], 0.25f);
        QCOMPARE(g.heard[1024 + 480], chime.samples[480 * 2]);
    }

    void itMixesAndNeverOverflows()
    {
        Graph g;
        g.quantum = 1024;
        const SoundMixer::Clip loud = tone(4800, 0.9f);
        QVERIFY(g.play(loud, 0, 0.5f));
        g.cycle();
        QCOMPARE(g.heard[0], 0.45f);
        for (int i = 0; i < SoundMixer::MaxVoices + 4; ++i)
            QVERIFY(g.play(loud, g.now()));
        g.cycle();
        QCOMPARE(g.heard[1024], 1.0f);
        g.until(g.now() + 2000 * Ms);
        QVERIFY(g.mixer.resting());
    }

    // Nobody takes the sounds (the server is gone): play() says so, and does
    // not write over what waits.
    void itSaysWhenItIsFull()
    {
        SoundMixer mixer;
        const SoundMixer::Clip tick = tone(960);
        int taken = 0;
        while (mixer.play(&tick, 1, 0) && taken < 1000)
            ++taken;
        QCOMPARE(taken, 64);
        QVERIFY(!mixer.resting());
    }

    void stopSilencesAndComesToRest()
    {
        Graph g;
        g.quantum = 1024;
        const SoundMixer::Clip chime = tone(48000);
        QVERIFY(g.play(chime, 0));
        g.cycle();
        QVERIFY(g.mixer.stopAll());
        g.cycle();
        QCOMPARE(g.heard[1024], 0.0f);
        QVERIFY(!g.mixer.resting());
        g.until(g.now() + 1100 * Ms);
        QVERIFY(g.mixer.resting());
        // A stop at rest is activity too: the stream that was about to go off
        // asks again, instead of staying on for good.
        QVERIFY(g.mixer.stopAll());
        g.cycle();
        QVERIFY(!g.mixer.resting());
        g.until(g.now() + 1100 * Ms);
        QVERIFY(g.mixer.resting());
    }
};

QTEST_GUILESS_MAIN(SoundMixerTest)
#include "sound_mixer_test.moc"
