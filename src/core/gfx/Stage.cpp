// SPDX-License-Identifier: GPL-3.0-or-later
#include "gfx/Stage.h"

#include <QPainter>

#include <algorithm>

namespace qe {

void Stage::setPalette(const Palette &p)
{
    m_palette = p;
    for (const SpritePtr &sprite : m_sprites)
        reconvertSprite(*sprite, m_palette);
    ++m_paletteVersion;
    ++m_generation;
}

void Stage::add(const SpritePtr &sprite)
{
    // Insert after every sprite with z <= the new z: later added sprites of the
    // same z are on top.
    const auto it = std::upper_bound(m_sprites.begin(), m_sprites.end(), sprite,
                                     [](const SpritePtr &a, const SpritePtr &b) { return a->z < b->z; });
    m_sprites.insert(it, sprite);
    ++m_generation;
}

void Stage::remove(const SpritePtr &sprite)
{
    const auto it = std::find(m_sprites.begin(), m_sprites.end(), sprite);
    if (it != m_sprites.end()) {
        m_sprites.erase(it);
        ++m_generation;
    }
}

void Stage::clear()
{
    m_sprites.clear();
    ++m_generation;
}

void Stage::resort()
{
    std::stable_sort(m_sprites.begin(), m_sprites.end(),
                     [](const SpritePtr &a, const SpritePtr &b) { return a->z < b->z; });
    ++m_generation;
}

SpritePtr Stage::hitTest(const QPoint &p) const
{
    for (auto it = m_sprites.rbegin(); it != m_sprites.rend(); ++it) {
        if ((*it)->hits(p))
            return *it;
    }
    return nullptr;
}

QImage Stage::render() const
{
    QImage out(kWidth, kHeight, QImage::Format_RGB32);
    out.fill(Qt::black);
    QPainter painter(&out);
    for (const SpritePtr &s : m_sprites) {
        if (s->visible && !s->image.isNull())
            painter.drawImage(s->pos, s->image, s->source);
    }
    return out;
}

} // namespace qe
