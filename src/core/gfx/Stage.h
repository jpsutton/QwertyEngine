// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Sprite.h"

#include <QImage>
#include <QPoint>

#include <vector>

namespace qe {

// The 640x480 compositing surface of the original (spec 03 §4, 07 §4): z-ordered
// sprites over black. Higher z is on top; sprites of equal z stack in the order
// they were added. Everything is redrawn on demand, which replaces the
// original's dirty-rectangle bookkeeping.
class Stage
{
public:
    static constexpr int kWidth = 640;
    static constexpr int kHeight = 480;

    // The screen palette (spec 07 §4.3). Starts all black; each change bumps
    // paletteVersion() so remapped animations rebuild their translation tables.
    const Palette &palette() const { return m_palette; }
    void setPalette(const Palette &p);
    int paletteVersion() const { return m_paletteVersion; }

    void add(const SpritePtr &sprite);
    void remove(const SpritePtr &sprite);
    void clear();
    // Re-sort after a sprite's z changed.
    void resort();

    // Topmost visible sprite at `p`, or null.
    SpritePtr hitTest(const QPoint &p) const;

    // Composite the whole stage. `generation()` changes whenever sprites or the
    // palette were touched through the stage (see touch()).
    QImage render() const;
    // Call after changing a sprite's frame, position or visibility.
    void touch() { ++m_generation; }
    quint64 generation() const { return m_generation; }

    const std::vector<SpritePtr> &sprites() const { return m_sprites; }

private:
    std::vector<SpritePtr> m_sprites; // sorted by (z, insertion order)
    Palette m_palette = blackPalette();
    int m_paletteVersion = 0;
    quint64 m_generation = 0;
};

} // namespace qe
