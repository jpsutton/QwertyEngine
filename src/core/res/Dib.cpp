// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/Dib.h"

#include <cstdint>
#include <cstring>

namespace qe {

namespace {

quint16 u16(const uint8_t *p) { return quint16(p[0] | (p[1] << 8)); }
quint32 u32(const uint8_t *p) { return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24); }

} // namespace

QImage dibToImage(QByteArrayView dib, QString *error)
{
    auto reject = [&](const QString &why) {
        if (error)
            *error = why;
        return QImage();
    };

    if (dib.size() < 40)
        return reject(QStringLiteral("DIB is shorter than its header"));
    const auto *p = reinterpret_cast<const uint8_t *>(dib.constData());
    const quint32 headerSize = u32(p);
    if (headerSize < 40)
        return reject(QStringLiteral("unsupported DIB header size %1").arg(headerSize));
    const qint32 width = static_cast<qint32>(u32(p + 4));
    const qint32 rawHeight = static_cast<qint32>(u32(p + 8));
    const quint16 bitCount = u16(p + 14);
    const quint32 compression = u32(p + 16);
    const quint32 colorsUsed = u32(p + 32);
    if (compression != 0)
        return reject(QStringLiteral("compressed DIB (%1)").arg(compression));
    if (width <= 0 || rawHeight == 0 || width > 16384 || qAbs(rawHeight) > 16384)
        return reject(QStringLiteral("bad DIB size %1x%2").arg(width).arg(rawHeight));
    const bool bottomUp = rawHeight > 0;
    const int height = qAbs(rawHeight);

    int paletteCount = 0;
    if (bitCount <= 8)
        paletteCount = colorsUsed != 0 ? int(colorsUsed) : (1 << bitCount);
    if (bitCount != 1 && bitCount != 4 && bitCount != 8 && bitCount != 24 && bitCount != 32)
        return reject(QStringLiteral("unsupported bit depth %1").arg(bitCount));
    if (paletteCount > 256)
        return reject(QStringLiteral("palette of %1 entries").arg(paletteCount));

    const qsizetype paletteOffset = qsizetype(headerSize);
    const qsizetype pixelOffset = paletteOffset + qsizetype(paletteCount) * 4;
    const qsizetype stride = ((qsizetype(width) * bitCount + 31) / 32) * 4;
    if (pixelOffset + stride * height > dib.size())
        return reject(QStringLiteral("DIB pixel data is cut short"));

    const bool indexed = bitCount <= 8;
    QImage image(width, height, indexed ? QImage::Format_Indexed8 : QImage::Format_RGB32);
    if (image.isNull())
        return reject(QStringLiteral("cannot allocate %1x%2 image").arg(width).arg(height));

    if (indexed) {
        QList<QRgb> table(256, qRgb(0, 0, 0));
        for (int i = 0; i < paletteCount; ++i) {
            const uint8_t *e = p + paletteOffset + i * 4;
            table[i] = qRgb(e[2], e[1], e[0]); // stored as B, G, R, reserved
        }
        image.setColorTable(table);
    }

    for (int y = 0; y < height; ++y) {
        const uint8_t *src = p + pixelOffset + stride * (bottomUp ? height - 1 - y : y);
        uchar *dst = image.scanLine(y);
        switch (bitCount) {
        case 1:
            for (int x = 0; x < width; ++x)
                dst[x] = (src[x >> 3] >> (7 - (x & 7))) & 1;
            break;
        case 4:
            for (int x = 0; x < width; ++x)
                dst[x] = (x & 1) ? (src[x >> 1] & 0x0F) : (src[x >> 1] >> 4);
            break;
        case 8:
            memcpy(dst, src, size_t(width));
            break;
        case 24:
            for (int x = 0; x < width; ++x)
                reinterpret_cast<QRgb *>(dst)[x] = qRgb(src[x * 3 + 2], src[x * 3 + 1], src[x * 3]);
            break;
        case 32:
            for (int x = 0; x < width; ++x)
                reinterpret_cast<QRgb *>(dst)[x] = qRgb(src[x * 4 + 2], src[x * 4 + 1], src[x * 4]);
            break;
        }
    }
    return image;
}

Bitmap dibToBitmap(QByteArrayView dib, QString *error)
{
    Bitmap b;
    b.image = dibToImage(dib, error);
    if (b.image.isNull() || b.image.format() != QImage::Format_Indexed8)
        return b;
    // The first stored row is the bottom row of a bottom-up DIB, the top row of a
    // top-down one.
    const auto *p = reinterpret_cast<const uint8_t *>(dib.constData());
    const bool bottomUp = static_cast<qint32>(u32(p + 8)) > 0;
    b.keyIndex = b.image.pixelIndex(0, bottomUp ? b.image.height() - 1 : 0);
    return b;
}

} // namespace qe
