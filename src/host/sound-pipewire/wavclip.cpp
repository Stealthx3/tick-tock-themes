// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "wavclip.h"

#include <QFile>
#include <QUrl>
#include <QtEndian>

#include <cmath>
#include <cstring>

namespace ticktock::themes
{

namespace
{
QString pathOf(const QString &fileOrUrl)
{
    if (fileOrUrl.startsWith(QLatin1String("qrc:")))
        return fileOrUrl.mid(3); // ":/..."
    if (fileOrUrl.startsWith(QLatin1String("file:")))
        return QUrl(fileOrUrl).toLocalFile();
    return fileOrUrl;
}

std::vector<float> fail(QString *error, const QString &why)
{
    if (error)
        *error = why;
    return {};
}

/// One sample, as -1 to 1.
float sampleAt(const char *p, int tag, int bits)
{
    if (tag == 3)
        return qFromLittleEndian<float>(p);
    switch (bits) {
    case 8:
        return (float(uchar(*p)) - 128.0f) / 128.0f;
    case 16:
        return float(qFromLittleEndian<qint16>(p)) / 32768.0f;
    case 24: {
        const auto *u = reinterpret_cast<const uchar *>(p);
        qint32 v = qint32(quint32(u[0]) << 8 | quint32(u[1]) << 16 | quint32(u[2]) << 24);
        return float(v) / 2147483648.0f;
    }
    default:
        return float(qFromLittleEndian<qint32>(p)) / 2147483648.0f;
    }
}
} // namespace

std::vector<float> readWavStereo(const QString &fileOrUrl, QString *error, int *channelsOut)
{
    QFile f(pathOf(fileOrUrl));
    if (!f.open(QIODevice::ReadOnly))
        return fail(error, QStringLiteral("cannot read %1").arg(fileOrUrl));
    const QByteArray all = f.readAll();
    if (all.size() < 12 || !all.startsWith("RIFF") || all.mid(8, 4) != "WAVE")
        return fail(error, QStringLiteral("%1 is not a WAV file").arg(fileOrUrl));
    int tag = 0, channels = 0, rate = 0, bits = 0;
    const char *data = nullptr;
    qsizetype dataSize = 0;
    for (qsizetype at = 12; at + 8 <= all.size();) {
        const QByteArray id = all.mid(at, 4);
        const qsizetype size = qFromLittleEndian<quint32>(all.constData() + at + 4);
        const qsizetype body = at + 8;
        if (id == "fmt " && size >= 16 && body + 16 <= all.size()) {
            const char *p = all.constData() + body;
            tag = qFromLittleEndian<quint16>(p);
            channels = qFromLittleEndian<quint16>(p + 2);
            rate = int(qFromLittleEndian<quint32>(p + 4));
            bits = qFromLittleEndian<quint16>(p + 14);
            if (tag == 0xFFFE && size >= 40 && body + 40 <= all.size()) // WAVE_FORMAT_EXTENSIBLE
                tag = qFromLittleEndian<quint16>(p + 24);
        } else if (id == "data") {
            data = all.constData() + body;
            dataSize = qMin(size, all.size() - body);
        }
        at = body + size + (size & 1);
    }
    const bool pcm = tag == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
    const bool flt = tag == 3 && bits == 32;
    if (tag != 0 && !pcm && !flt)
        return fail(error, QStringLiteral("%1 is %2-bit in format %3, which cannot be played").arg(fileOrUrl).arg(bits).arg(tag));
    const int frameBytes = channels * bits / 8;
    if (channels < 1 || rate < 1 || !data || frameBytes < 1 || dataSize < frameBytes)
        return fail(error, QStringLiteral("%1 has no sound in it").arg(fileOrUrl));
    if (channelsOut)
        *channelsOut = channels;

    const qsizetype frames = dataSize / frameBytes;
    std::vector<float> stereo(size_t(frames) * 2);
    const int step = bits / 8;
    for (qsizetype i = 0; i < frames; ++i) {
        const char *frame = data + i * frameBytes;
        const float left = sampleAt(frame, tag, bits);
        const float right = channels > 1 ? sampleAt(frame + step, tag, bits) : left;
        stereo[size_t(2 * i)] = left;
        stereo[size_t(2 * i + 1)] = right;
    }
    if (rate == ClipRate)
        return stereo;
    // Another rate: linear resampling to 48 kHz (theme files are checked to be
    // 48 kHz when the theme loads; this only keeps others audible).
    const qsizetype out = qsizetype(std::llround(double(frames) * ClipRate / rate));
    std::vector<float> resampled(size_t(out) * 2);
    for (qsizetype i = 0; i < out; ++i) {
        const double src = double(i) * rate / ClipRate;
        const qsizetype a = qMin(qsizetype(src), frames - 1);
        const qsizetype b = qMin(a + 1, frames - 1);
        const float t = float(src - double(a));
        for (int c = 0; c < 2; ++c)
            resampled[size_t(2 * i + c)] = stereo[size_t(2 * a + c)] * (1 - t) + stereo[size_t(2 * b + c)] * t;
    }
    return resampled;
}

} // namespace ticktock::themes
