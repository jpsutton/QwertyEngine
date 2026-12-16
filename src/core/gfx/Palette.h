// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QImage>
#include <QList>

#include <array>

namespace qe {

// A 256-entry colour table: the "screen palette" of the original (spec 07 §4.3).
using Palette = std::array<QRgb, 256>;

// An all-black palette (the screen palette at start-up).
Palette blackPalette();

// The colour table of an indexed image, padded with black to 256 entries.
Palette paletteOf(const QImage &indexed);
Palette paletteOf(const QList<QRgb> &table);

// Index translation table from a source palette into the screen palette, by the
// original's nearest-colour rule (spec 07 §4.2.1):
//  - if the screen palette has exactly the source colour at the same index, map
//    the index to itself;
//  - otherwise take the first screen entry with the least squared RGB distance,
//    stopping early at a distance below 2.
using Translation = std::array<uchar, 256>;
Translation nearestTranslation(const Palette &source, const Palette &screen);
bool isIdentity(const Translation &t);

} // namespace qe
