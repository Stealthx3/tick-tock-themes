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

// The true peak (ITU-R BS.1770-4 annex 2): 4x oversampled through a
// 12-tap-per-phase windowed sinc, as tools/generate-theme-assets.py does.
double truePeak(const std::vector<double> &x)
{
    constexpr int factor = 4, half = 6;
    double peak = 0;
    for (int p = 0; p < factor; ++p) {
        double taps[2 * half];
        for (int k = -half + 1, j = 0; k <= half; ++k, ++j) {
            const double t = k - double(p) / factor;
            const double sinc = std::abs(t) < 1e-12 ? 1.0 : std::sin(M_PI * t) / (M_PI * t);
            const double window = std::abs(t) < half ? 0.5 * (1 + std::cos(M_PI * t / half)) : 0.0;
            taps[j] = sinc * window;
        }
        for (size_t i = 0; i < x.size(); ++i) {
            double acc = 0;
            for (int j = 0; j < 2 * half; ++j) {
                const qsizetype k = qsizetype(i) + j - half + 1;
                if (k >= 0 && k < qsizetype(x.size()))
                    acc += x[size_t(k)] * taps[j];
            }
            peak = std::max(peak, std::abs(acc));
        }
    }
    return peak;
}

// The share of power between 2 and 5 kHz, exactly: the DFT's bins there
// (Goertzel), against all of it (Parseval). A filter's skirts would count a
// partial just below 2 kHz as in the band.
double midShare(const std::vector<double> &x)
{
    const size_t n = x.size();
    const size_t from = size_t(std::ceil(2000.0 * double(n) / Rate)), to = size_t(std::floor(5000.0 * double(n) / Rate));
    double band = 0;
    for (size_t k = from; k <= to; ++k) {
        const double w = 2 * M_PI * double(k) / double(n), c = 2 * std::cos(w);
        double s1 = 0, s2 = 0;
        for (double v : x) {
            const double s0 = v + c * s1 - s2;
            s2 = s1, s1 = s0;
        }
        band += s1 * s1 + s2 * s2 - c * s1 * s2; // |X_k|^2
    }
    return 2 * band / double(n) / std::max(1e-30, power(x));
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
        for (const QString &theme : {QStringLiteral("ember"), QStringLiteral("petal")}) {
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
                add(it.key(), it.value().toObject(), it.key() == QLatin1String("pull")); // a loop too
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
            // TH-06: Ember's feedback under -9 dBTP; Petal (a test theme)
            // under -1.
            const double ceiling = file.contains(QLatin1String("/ember/")) ? -9.0 : -1.0;
            const double tp = dB(truePeak(x));
            QVERIFY2(tp <= ceiling + 0.1, qPrintable(QStringLiteral("true peak %1 dBTP").arg(tp)));
            // TH-05: Ember's most repeated sounds keep their main partials out
            // of 2-5 kHz, where repeated clicks tire.
            static const QStringList repeated{QStringLiteral("ember open"), QStringLiteral("ember aim"), QStringLiteral("ember tick"),
                                              QStringLiteral("ember back"), QStringLiteral("ember submenu"), QStringLiteral("ember detent"),
                                              QStringLiteral("ember select")};
            if (repeated.contains(QString::fromLatin1(QTest::currentDataTag()))) {
                const double mid = midShare(x);
                QVERIFY2(mid <= 0.25, qPrintable(QStringLiteral("%1 % of the power at 2-5 kHz").arg(100 * mid)));
            }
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
            // No seam: the step from the last sample to the first is no larger
            // than the largest inside.
            double most = 0;
            for (size_t i = 1; i < x.size(); ++i)
                most = std::max(most, std::abs(x[i] - x[i - 1]));
            QVERIFY(std::abs(x.front() - x.back()) <= most);
        }

        if (!std::isnan(loudness)) {
            const double got = loop ? integrated(x) : momentaryMax(x);
            QVERIFY2(std::abs(got - loudness) <= 0.5, qPrintable(QStringLiteral("%1 LUFS, recorded %2").arg(got).arg(loudness)));
        }
    }
};

QTEST_GUILESS_MAIN(ThemeAssetsTest)
#include "theme_assets_test.moc"
