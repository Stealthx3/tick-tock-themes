// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The native PipeWire backend (src/host/sound-pipewire): theme WAV files
// decoded to 48 kHz stereo, and, with a PipeWire server, a stream that is
// active only while a sound plays.

#include "soundbackend.h"

#include <QDir>
#include <QFile>
#include <QPluginLoader>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>

using ticktock::themes::SoundBackend;
using ticktock::themes::SoundLoops;

namespace
{
QByteArray le16(quint16 v)
{
    QByteArray b(2, 0);
    qToLittleEndian(v, b.data());
    return b;
}
QByteArray le32(quint32 v)
{
    QByteArray b(4, 0);
    qToLittleEndian(v, b.data());
    return b;
}
QByteArray wav(quint16 tag, quint16 channels, quint32 rate, quint16 bits, const QByteArray &data, bool extensible = false)
{
    QByteArray fmt = le16(extensible ? 0xFFFE : tag) + le16(channels) + le32(rate) + le32(rate * channels * bits / 8) + le16(channels * bits / 8) + le16(bits);
    if (extensible)
        fmt += le16(22) + le16(bits) + le32(3) + le16(tag) + QByteArray(14, 0);
    QByteArray body = "WAVE" + QByteArray("fmt ") + le32(fmt.size()) + fmt;
    body += QByteArray("LIST") + le32(3) + QByteArray("abc") + QByteArray(1, 0); // odd: padded
    body += QByteArray("data") + le32(data.size()) + data;
    return "RIFF" + le32(body.size()) + body;
}
} // namespace

class SoundPipeWireTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QObject *m_plugin = nullptr;
    SoundBackend *m_backend = nullptr;

    QString write(const QString &name, const QByteArray &bytes)
    {
        QFile f(m_dir.filePath(name));
        if (!f.open(QIODevice::WriteOnly))
            return {};
        f.write(bytes);
        return f.fileName();
    }
    int frames(int sound)
    {
        int n = -1;
        QMetaObject::invokeMethod(m_plugin, "frames", Q_RETURN_ARG(int, n), Q_ARG(int, sound));
        return n;
    }
    bool streamActive()
    {
        bool active = false;
        QMetaObject::invokeMethod(m_plugin, "streamActive", Q_RETURN_ARG(bool, active));
        return active;
    }
    int played()
    {
        int n = 0;
        QMetaObject::invokeMethod(m_plugin, "played", Q_RETURN_ARG(int, n));
        return n;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QPluginLoader loader(QStringLiteral(PIPEWIRE_PLUGIN));
        m_plugin = loader.instance();
        QVERIFY2(m_plugin, qPrintable(loader.errorString()));
        m_backend = qobject_cast<SoundBackend *>(m_plugin);
        QVERIFY(m_backend);
        QCOMPARE(m_backend->name(), QStringLiteral("pipewire"));
    }

    void decodesEachFormat_data()
    {
        QTest::addColumn<int>("tag");
        QTest::addColumn<int>("channels");
        QTest::addColumn<int>("rate");
        QTest::addColumn<int>("bits");
        QTest::addColumn<bool>("extensible");
        QTest::addColumn<int>("expectedFrames");
        QTest::newRow("16-bit stereo") << 1 << 2 << 48000 << 16 << false << 480;
        QTest::newRow("16-bit mono") << 1 << 1 << 48000 << 16 << false << 480;
        QTest::newRow("8-bit") << 1 << 2 << 48000 << 8 << false << 480;
        QTest::newRow("24-bit") << 1 << 2 << 48000 << 24 << false << 480;
        QTest::newRow("24-bit extensible") << 1 << 2 << 48000 << 24 << true << 480;
        QTest::newRow("32-bit") << 1 << 2 << 48000 << 32 << false << 480;
        QTest::newRow("float") << 3 << 2 << 48000 << 32 << false << 480;
        QTest::newRow("six channels") << 1 << 6 << 48000 << 16 << false << 480;
        QTest::newRow("44.1 kHz, resampled") << 1 << 2 << 44100 << 16 << false << 480;
    }
    // 10 ms of sound in each format a theme might carry, as 48 kHz frames.
    void decodesEachFormat()
    {
        QFETCH(int, tag);
        QFETCH(int, channels);
        QFETCH(int, rate);
        QFETCH(int, bits);
        QFETCH(bool, extensible);
        QFETCH(int, expectedFrames);
        const int inFrames = rate / 100;
        const QString file = write(QStringLiteral("%1-%2-%3-%4-%5.wav").arg(tag).arg(channels).arg(rate).arg(bits).arg(extensible),
                                   wav(quint16(tag), quint16(channels), quint32(rate), quint16(bits), QByteArray(inFrames * channels * bits / 8, char(0x10)), extensible));
        QString error;
        const int id = m_backend->load(file, &error);
        QVERIFY2(id >= 0, qPrintable(error));
        QCOMPARE(frames(id), expectedFrames);
        QCOMPARE(m_backend->load(file, &error), id); // loaded once
    }

    void refusesWhatItCannotPlay()
    {
        QString error;
        QCOMPARE(m_backend->load(m_dir.filePath(QStringLiteral("missing.wav")), &error), -1);
        QVERIFY(error.contains(QLatin1String("cannot read")));
        QCOMPARE(m_backend->load(write(QStringLiteral("text.wav"), "not a wav file at all"), &error), -1);
        QVERIFY(error.contains(QLatin1String("not a WAV")));
        QCOMPARE(m_backend->load(write(QStringLiteral("adpcm.wav"), wav(2, 1, 48000, 4, QByteArray(10, 0))), &error), -1);
        QVERIFY(error.contains(QLatin1String("cannot be played")));
        QCOMPARE(m_backend->load(write(QStringLiteral("empty.wav"), wav(1, 1, 48000, 16, QByteArray())), &error), -1);
        QVERIFY(error.contains(QLatin1String("no sound")));
        QVERIFY(!m_backend->play(-1, 1.0f));
        QVERIFY(!m_backend->play(9999, 1.0f));
    }

    void embersSoundsLoad()
    {
        const QDir sounds(QStringLiteral(THEMES_DIR "/ember/sounds"));
        const QStringList files = sounds.entryList({QStringLiteral("*.wav")});
        QVERIFY(!files.isEmpty());
        for (const QString &name : files) {
            QString error;
            const int id = m_backend->load(sounds.filePath(name), &error);
            QVERIFY2(id >= 0, qPrintable(name + QStringLiteral(": ") + error));
            QVERIFY(frames(id) > 0);
        }
    }

    // With a server: inactive before, active while sounds play (two at once,
    // mixed), inactive again once they have played.
    void theStreamIsActiveOnlyWhileASoundPlays()
    {
        if (!m_backend->isAvailable())
            QSKIP("no PipeWire server here: the rest needs one (the Dell run with a private PipeWire)");
        const int id = m_backend->load(write(QStringLiteral("play.wav"), wav(1, 2, 48000, 16, QByteArray(4800 * 4, 0))), nullptr); // 100 ms
        QVERIFY(id >= 0);
        QTRY_VERIFY(!streamActive());
        const int before = played();
        QVERIFY(m_backend->play(id, 0.0f));
        QVERIFY(m_backend->play(id, 0.0f));
        QVERIFY(streamActive());
        QTRY_COMPARE_WITH_TIMEOUT(played(), before + 2, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(!streamActive(), 3000);
        // And again, after it went inactive.
        QVERIFY(m_backend->play(id, 0.0f));
        QTRY_COMPARE_WITH_TIMEOUT(played(), before + 3, 2000);
        QTRY_VERIFY_WITH_TIMEOUT(!streamActive(), 3000);
    }

    // A loop (the Table's ambiance) keeps the stream on while its volume is
    // above 0, and lets it rest once it is 0; above 0 again, it is on again.
    void aLoopKeepsTheStreamOnWhileItIsHeard()
    {
        auto *loops = qobject_cast<SoundLoops *>(m_plugin);
        QVERIFY(loops);
        QCOMPARE(loops->startLoop(-1), -1);
        if (!m_backend->isAvailable())
            QSKIP("no PipeWire server here: the rest needs one (the Dell run with a private PipeWire)");
        const int id = m_backend->load(QStringLiteral(THEMES_DIR "/ember/sounds/warm-room-tone.wav"), nullptr);
        QVERIFY(id >= 0);
        QTRY_VERIFY_WITH_TIMEOUT(!streamActive(), 3000);
        const int loop = loops->startLoop(id);
        QVERIFY(loop >= 0);
        QVERIFY(!streamActive()); // silent until it has a volume
        QVERIFY(loops->setLoopVolume(loop, 0.01f));
        QVERIFY(streamActive());
        QTest::qWait(2000);
        QVERIFY(streamActive());
        QVERIFY(loops->setLoopVolume(loop, 0));
        QTRY_VERIFY_WITH_TIMEOUT(!streamActive(), 3000);
        QVERIFY(loops->setLoopVolume(loop, 0.01f));
        QVERIFY(streamActive());
        loops->stopLoop(loop);
        QTRY_VERIFY_WITH_TIMEOUT(!streamActive(), 3000);
    }
};

QTEST_GUILESS_MAIN(SoundPipeWireTest)
#include "sound_pipewire_test.moc"
