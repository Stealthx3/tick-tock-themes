// SPDX-FileCopyrightText: Tick-Tock contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "wavcheck.h"

#include <QFile>
#include <QtEndian>

namespace ticktock::themes
{

QString wavProblem(const QUrl &url)
{
    QFile file(url.scheme() == QLatin1String("qrc") ? QLatin1Char(':') + url.path(QUrl::FullyDecoded) : url.toLocalFile());
    if (!file.open(QIODevice::ReadOnly))
        return QStringLiteral("cannot be read");
    const QString cutShort = QStringLiteral("is cut short");
    const QByteArray riff = file.read(12);
    const bool bigEndian = riff.startsWith("RIFX");
    if ((!bigEndian && !riff.startsWith("RIFF")) || riff.mid(8) != "WAVE")
        return QStringLiteral("is not a WAV file");
    qint64 sampleBytes = 0; // known once the "fmt " chunk is read
    while (!file.atEnd()) {
        const QByteArray head = file.read(8);
        if (head.size() < 8)
            return cutShort;
        const char *at = head.constData() + 4;
        const qint64 size = bigEndian ? qFromBigEndian<quint32>(at) : qFromLittleEndian<quint32>(at);
        if (size > file.size() - file.pos())
            return cutShort;
        const qint64 next = file.pos() + size + size % 2; // chunks are padded to even
        if (head.startsWith("fmt ") && sampleBytes == 0) {
            const QByteArray format = file.read(16);
            if (size < 16)
                return QStringLiteral("has no usable format");
            const char *bits = format.constData() + 14;
            sampleBytes = (bigEndian ? qFromBigEndian<quint16>(bits) : qFromLittleEndian<quint16>(bits)) / 8;
            if (sampleBytes == 0)
                return QStringLiteral("has no usable format");
        } else if (head.startsWith("data") && sampleBytes > 0) {
            if (size == 0)
                return QStringLiteral("has no sound in it");
            return size % sampleBytes == 0 ? QString() : QStringLiteral("ends in the middle of a sample");
        }
        if (!file.seek(qMin(next, file.size())))
            return cutShort;
    }
    return QStringLiteral("has no sound in it");
}

} // namespace ticktock::themes
