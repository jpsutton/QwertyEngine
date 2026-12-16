// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/Wav.h"

namespace qe {

namespace {

quint16 u16(QByteArrayView b, qsizetype off)
{
    const auto *p = reinterpret_cast<const uchar *>(b.constData()) + off;
    return quint16(p[0] | (p[1] << 8));
}

quint32 u32(QByteArrayView b, qsizetype off)
{
    const auto *p = reinterpret_cast<const uchar *>(b.constData()) + off;
    return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24);
}

} // namespace

bool parseWav(QByteArrayView file, WavInfo *info, QString *error)
{
    auto fail = [&](const QString &why) {
        if (error)
            *error = why;
        return false;
    };
    if (file.size() < 12 || file.first(4) != "RIFF" || file.sliced(8, 4) != "WAVE")
        return fail(QStringLiteral("not a RIFF WAVE file"));
    bool haveFmt = false;
    bool haveData = false;
    WavInfo w;
    qsizetype at = 12;
    while (at + 8 <= file.size()) {
        const QByteArrayView id = file.sliced(at, 4);
        qsizetype size = qsizetype(u32(file, at + 4));
        const qsizetype body = at + 8;
        if (id == "fmt " && size >= 16 && body + 16 <= file.size()) {
            w.format = u16(file, body);
            w.channels = u16(file, body + 2);
            w.sampleRate = u32(file, body + 4);
            w.blockAlign = u16(file, body + 12);
            w.bitsPerSample = u16(file, body + 14);
            haveFmt = true;
        } else if (id == "data") {
            // A damaged length is clamped to what the file holds.
            size = qMin(size, file.size() - body);
            w.dataOffset = body;
            w.dataSize = size;
            haveData = true;
        }
        at = body + size + (size & 1);
    }
    if (!haveFmt)
        return fail(QStringLiteral("WAVE has no fmt chunk"));
    if (!haveData)
        return fail(QStringLiteral("WAVE has no data chunk"));
    *info = w;
    return true;
}

} // namespace qe
