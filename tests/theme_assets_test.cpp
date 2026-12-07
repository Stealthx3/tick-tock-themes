// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The shipped sounds themselves, not their records (audit 2026-12-06: TH-01,
// TH-07, TH-09, TH-10, NT-25): every file a theme names is PCM 16-bit mono at
// 48 kHz, has no DC, no peak above -1 dBFS and almost nothing below 30 Hz; a
// sound that is not a loop starts and ends on 0 with a quiet tail; a file
// with a `loudness` record measures within half a unit of it (ITU-R
// BS.1770-4, the method of tools/generate-theme-assets.py); and the ambiance
// has at least 30 % of its power above 150 Hz, where a laptop speaker plays.

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QtEndian>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
constexpr double Rate = 48000;

struct Wav {
    QString error;
    int format = 0, channels = 0, rate = 0, bits = 0;
    std::vector<double> samples;
};

Wav readWav(const QString &path)
{
    Wav w;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        w.error = QStringLiteral("cannot open");
        return w;
    }
    const QByteArray data = f.readAll();
    if (data.size() < 12 || !data.startsWith("RIFF") || data.mid(8, 4) != "WAVE") {
        w.error = QStringLiteral("not RIFF WAVE");
        return w;
    }
    qsizetype at = 12;
    while (at + 8 <= data.size()) {
        const QByteArray id = data.mid(at, 4);
        const quint32 size = qFromLittleEndian<quint32>(data.constData() + at + 4);
        const char *body = data.constData() + at + 8;
        if (at + 8 + qsizetype(size) > data.size())
            break;
        if (id == "fmt " && size >= 16) {
            w.format = qFromLittleEndian<quint16>(body);
            w.channels = qFromLittleEndian<quint16>(body + 2);
            w.rate = int(qFromLittleEndian<quint32>(body + 4));
            w.bits = qFromLittleEndian<quint16>(body + 14);
        } else if (id == "data" && w.bits == 16) {
            w.samples.reserve(size / 2);
            for (quint32 i = 0; i + 1 < size; i += 2)
                w.samples.push_back(qFromLittleEndian<qint16>(body + i) / 32768.0);
        }
        at += 8 + size + (size & 1);
    }
    if (w.samples.empty())
        w.error = QStringLiteral("no 16-bit data");
    return w;
}

struct Biquad {
    double b0, b1, b2, a1, a2;
};

std::vector<double> run(const std::vector<double> &x, const Biquad &f)
{
    std::vector<double> y(x.size());
    double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        const double v = f.b0 * x[i] + f.b1 * x1 + f.b2 * x2 - f.a1 * y1 - f.a2 * y2;
        x2 = x1, x1 = x[i], y2 = y1, y1 = v;
        y[i] = v;
    }
    return y;
}

// RBJ low or high pass. A 4th-order Butterworth is two of them, at Q 0.5412
// and 1.3066.
Biquad pass(bool high, double f0, double q)
{
    const double w = 2 * M_PI * f0 / Rate, alpha = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + alpha;
    const double b1 = high ? -(1 + c) : 1 - c, b0 = high ? (1 + c) / 2 : (1 - c) / 2;
    return {b0 / a0, b1 / a0, b0 / a0, -2 * c / a0, (1 - alpha) / a0};
}

double power(const std::vector<double> &x)
{
    double p = 0;
    for (double v : x)
        p += v * v;
    return p;
}

// The share of power below (or above) f0, through a 4th-order Butterworth.
double share(const std::vector<double> &x, bool above, double f0)
{
    return power(run(run(x, pass(above, f0, 0.5412)), pass(above, f0, 1.3066))) / std::max(1e-30, power(x));
}

// ITU-R BS.1770-4's two K-weighting stages at 48 kHz.
std::vector<double> kWeighted(const std::vector<double> &x)
{
    double f0 = 1681.974450955533, gain = 3.999843853973347, q = 0.7071752369554196;
    double k = std::tan(M_PI * f0 / Rate);
    const double vh = std::pow(10, gain / 20), vb = std::pow(vh, 0.4996667741545416);
    double a0 = 1 + k / q + k * k;
    const Biquad shelf{(vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0, 2 * (k * k - 1) / a0,
                       (1 - k / q + k * k) / a0};
    f0 = 38.13547087602444, q = 0.5003270373238773;
    k = std::tan(M_PI * f0 / Rate);
    a0 = 1 + k / q + k * k;
    const Biquad highPass{1, -2, 1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0};
    return run(run(x, shelf), highPass);
}

double blockLoudness(const std::vector<double> &w, size_t start, size_t length)
{
    double p = 0;
    for (size_t i = start; i < start + length; ++i)
        p += w[i] * w[i];
    return -0.691 + 10 * std::log10(std::max(p / double(length), 1e-20));
}

// The loudest 400 ms window, the sound padded with 400 ms of silence.
double momentaryMax(std::vector<double> x)
{
    const size_t win = size_t(0.4 * Rate), hop = size_t(0.01 * Rate);
    x.resize(x.size() + win, 0.0);
    const std::vector<double> w = kWeighted(x);
    double best = -200;
    for (size_t i = 0; i + win <= w.size(); i += hop)
        best = std::max(best, blockLoudness(w, i, win));
    return best;
}

double integrated(const std::vector<double> &x)
{
    const std::vector<double> w = kWeighted(x);
    const size_t win = size_t(0.4 * Rate), hop = size_t(0.1 * Rate);
    std::vector<double> blocks;
    for (size_t i = 0; i + win <= w.size(); i += hop) {
        const double l = blockLoudness(w, i, win);
        if (l > -70)
            blocks.push_back(l);
    }
    auto mean = [](const std::vector<double> &ls) {
        double s = 0;
        for (double l : ls)
            s += std::pow(10, (l + 0.691) / 10);
        return -0.691 + 10 * std::log10(s / double(ls.size()));
    };
    if (blocks.empty())
        return -200;
    const double relative = mean(blocks) - 10;
    std::vector<double> kept;
    std::copy_if(blocks.begin(), blocks.end(), std::back_inserter(kept), [relative](double l) {
        return l > relative;
    });
    return mean(kept);
}

double dB(double v)
{
    return 20 * std::log10(std::max(v, 1e-12));
}
} // namespace

class ThemeAssetsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void soundsAreClean_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("loop");
        QTest::addColumn<double>("loudness"); // NaN: no record
        for (const QString theme : {QStringLiteral("ember"), QStringLiteral("petal")}) {
            QFile f(QStringLiteral(THEMES_DIR "/") + theme + QStringLiteral("/theme.json"));
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QJsonObject sounds = QJsonDocument::fromJson(f.readAll()).object().value(QLatin1String("sounds")).toObject();
            const QJsonObject feedback = sounds.value(QLatin1String("feedback")).toObject();
            auto add = [&](const QString &event, const QJsonObject &s, bool loop) {
                const QString file = QStringLiteral(THEMES_DIR "/") + theme + QLatin1Char('/') + s.value(QLatin1String("file")).toString();
                QTest::newRow(qPrintable(theme + QLatin1Char(' ') + event))
                    << file << loop << s.value(QLatin1String("loudness")).toDouble(std::nan(""));
            };
            for (auto it = feedback.begin(); it != feedback.end(); ++it)
                add(it.key(), it.value().toObject(), false);
            if (sounds.contains(QLatin1String("ambiance")))
                add(QStringLiteral("ambiance"), sounds.value(QLatin1String("ambiance")).toObject(), true);
        }
    }

    void soundsAreClean()
    {
        QFETCH(QString, file);
        QFETCH(bool, loop);
        QFETCH(double, loudness);
        const Wav w = readWav(file);
        QVERIFY2(w.error.isEmpty(), qPrintable(file + QStringLiteral(": ") + w.error));
        QCOMPARE(w.format, 1); // PCM
        QCOMPARE(w.bits, 16);
        QCOMPARE(w.channels, 1);
        QCOMPARE(w.rate, 48000); // PipeWire's rate: nothing resampled
        const std::vector<double> &x = w.samples;

        double sum = 0, peak = 0;
        for (double v : x) {
            sum += v;
            peak = std::max(peak, std::abs(v));
        }
        QVERIFY2(dB(std::abs(sum / double(x.size()))) < -60, "DC offset");
        QVERIFY2(dB(peak) <= -1.0, qPrintable(QStringLiteral("peak %1 dBFS").arg(dB(peak))));
        const double low = share(x, false, 30);
        QVERIFY2(low <= 0.02, qPrintable(QStringLiteral("%1 % of the power below 30 Hz").arg(100 * low)));

        if (!loop) {
            QCOMPARE(x.front(), 0.0);
            QCOMPARE(x.back(), 0.0);
            const size_t tail = size_t(0.002 * Rate);
            const std::vector<double> end(x.end() - qsizetype(tail), x.end());
            const double rms = std::sqrt(power(end) / double(tail));
            QVERIFY2(dB(rms) < -60, qPrintable(QStringLiteral("the last 2 ms at %1 dBFS").arg(dB(rms))));
        } else {
            // Heard on laptop speakers too, not only as rumble (TH-01).
            const double high = share(x, true, 150);
            QVERIFY2(high >= 0.30, qPrintable(QStringLiteral("only %1 % of the power above 150 Hz").arg(100 * high)));
        }

        if (!std::isnan(loudness)) {
            const double got = loop ? integrated(x) : momentaryMax(x);
            QVERIFY2(std::abs(got - loudness) <= 0.5, qPrintable(QStringLiteral("%1 LUFS, recorded %2").arg(got).arg(loudness)));
        }
    }
};

QTEST_GUILESS_MAIN(ThemeAssetsTest)
#include "theme_assets_test.moc"
