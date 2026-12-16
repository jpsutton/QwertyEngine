// SPDX-License-Identifier: GPL-3.0-or-later
#include "gfx/Palette.h"

namespace qe {

Palette blackPalette()
{
    Palette p;
    p.fill(qRgb(0, 0, 0));
    return p;
}

Palette paletteOf(const QList<QRgb> &table)
{
    Palette p = blackPalette();
    for (qsizetype i = 0; i < table.size() && i < 256; ++i)
        p[size_t(i)] = table[i] | 0xFF000000u;
    return p;
}

Palette paletteOf(const QImage &indexed)
{
    return paletteOf(indexed.colorTable());
}

Translation nearestTranslation(const Palette &source, const Palette &screen)
{
    Translation t{};
    auto rgb = [](QRgb c) { return c & 0x00FFFFFFu; };
    for (int i = 0; i < 256; ++i) {
        const QRgb c = source[size_t(i)];
        if (rgb(screen[size_t(i)]) == rgb(c)) {
            t[size_t(i)] = uchar(i);
            continue;
        }
        int best = 0;
        int bestDistance = 0x7FFFFFFF;
        for (int j = 0; j < 256; ++j) {
            const QRgb s = screen[size_t(j)];
            const int dr = qRed(c) - qRed(s);
            const int dg = qGreen(c) - qGreen(s);
            const int db = qBlue(c) - qBlue(s);
            const int d = dr * dr + dg * dg + db * db;
            if (d < bestDistance) {
                bestDistance = d;
                best = j;
                if (d < 2)
                    break;
            }
        }
        t[size_t(i)] = uchar(best);
    }
    return t;
}

bool isIdentity(const Translation &t)
{
    for (int i = 0; i < 256; ++i) {
        if (t[size_t(i)] != i)
            return false;
    }
    return true;
}

} // namespace qe
