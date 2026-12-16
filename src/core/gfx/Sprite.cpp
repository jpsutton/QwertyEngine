// SPDX-License-Identifier: GPL-3.0-or-later
#include "gfx/Sprite.h"

namespace qe {

bool Sprite::hits(const QPoint &p) const
{
    if (!visible || passThrough || !rect().contains(p))
        return false;
    if (opaque)
        return true;
    const QPoint local = hitFrame0 ? QPoint(p.x() - pos.x() + source.left(), p.y() - pos.y()) : p - pos + source.topLeft();
    if (!image.rect().contains(local))
        return false;
    return qAlpha(image.pixel(local)) != 0;
}

void Sprite::setFrame(int i, int frameHeight)
{
    source = QRect(0, i * frameHeight, source.width(), frameHeight).intersected(image.rect());
}

QImage colorize(const QImage &indexed, const Translation *translation, const Palette &colours, int key,
                bool keyOnTranslated)
{
    QImage out(indexed.size(), QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < indexed.height(); ++y) {
        const uchar *src = indexed.constScanLine(y);
        auto *dst = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < indexed.width(); ++x) {
            const int raw = src[x];
            const int mapped = translation ? (*translation)[size_t(raw)] : raw;
            const int tested = keyOnTranslated ? mapped : raw;
            dst[x] = (key >= 0 && tested == key) ? 0u : (colours[size_t(mapped)] | 0xFF000000u);
        }
    }
    return out;
}

SpritePtr makeBackground(const QImage &indexed)
{
    auto s = std::make_shared<Sprite>();
    s->image = colorize(indexed, nullptr, paletteOf(indexed), -1, false);
    s->source = s->image.rect();
    s->opaque = true;
    return s;
}

static int effectiveKey(const Bitmap &bitmap, bool transparent, int key)
{
    if (key == -1 || (key == -2 && !transparent))
        return -1;
    return key >= 0 ? key : bitmap.keyIndex;
}

SpritePtr makeBitmapSprite(const Bitmap &bitmap, const Palette &screen, bool transparent, int keyOverride)
{
    auto s = std::make_shared<Sprite>();
    const Palette own = paletteOf(bitmap.image);
    const Translation table = nearestTranslation(own, screen);
    const Translation *use = isIdentity(table) ? nullptr : &table;
    const int raw = effectiveKey(bitmap, transparent, keyOverride);
    const int key = raw < 0 ? -1 : (use ? table[size_t(raw)] : raw);
    s->image = colorize(bitmap.image, use, screen, key, true);
    s->source = s->image.rect();
    s->opaque = raw < 0;
    s->origin = std::make_shared<Bitmap>(bitmap);
    s->originTransparent = transparent;
    s->originKey = keyOverride;
    return s;
}

void reconvertSprite(Sprite &sprite, const Palette &screen)
{
    if (!sprite.origin || sprite.fixedColours)
        return;
    const Bitmap &bitmap = *sprite.origin;
    const Palette own = paletteOf(bitmap.image);
    const Translation table = nearestTranslation(own, screen);
    const Translation *use = isIdentity(table) ? nullptr : &table;
    const int raw = effectiveKey(bitmap, sprite.originTransparent, sprite.originKey);
    const int key = raw < 0 ? -1 : (use ? table[size_t(raw)] : raw);
    sprite.image = colorize(bitmap.image, use, screen, key, true);
}

QImage remapFrame(const QImage &indexedFrame, const Translation &translation, const Palette &screen)
{
    return colorize(indexedFrame, &translation, screen, 0, false);
}

} // namespace qe
