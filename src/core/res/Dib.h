// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>

namespace qe {

// Decode a type-0 object: a Windows DIB without a file header (spec 01 §4).
//
// 1-, 4- and 8-bit images come back as QImage::Format_Indexed8 with the palette
// padded to 256 entries and the pixel values left as palette indices: the engine
// draws transparency by index, never by colour (spec 01 §4, 07 §4.2). 24- and
// 32-bit images come back as Format_RGB32. A null image and *error set means the
// data is damaged.
QImage dibToImage(QByteArrayView dib, QString *error = nullptr);

// A decoded bitmap object together with its transparency key: the palette index
// of the first stored pixel of the DIB (bottom-left for the bottom-up DIBs of
// the disc). Sprites made from container bitmaps treat that index as transparent
// (spec 07 §4.2).
struct Bitmap {
    QImage image;
    int keyIndex = 0;
    bool isNull() const { return image.isNull(); }
};
Bitmap dibToBitmap(QByteArrayView dib, QString *error = nullptr);

} // namespace qe
