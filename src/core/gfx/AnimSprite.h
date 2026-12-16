// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Stage.h"
#include "res/Flc.h"

#include <QByteArray>

namespace qe {

// A game-layer FLC animation as a sprite in "remap mode" (spec 07 §4.2.1): its
// frames are translated from the animation's own palette to the screen palette,
// raw index 0 is transparent, and the translation is rebuilt only when the screen
// palette changes. All frames are decoded once.
class AnimSprite
{
public:
    // `data` is a complete FLC. The sprite is added to the stage (hidden until shown).
    AnimSprite(Stage &stage, const QByteArray &data, const QPoint &pos, int z);
    ~AnimSprite();
    AnimSprite(const AnimSprite &) = delete;
    AnimSprite &operator=(const AnimSprite &) = delete;

    bool valid() const { return !m_frames.isEmpty(); }
    int frameCount() const { return int(m_frames.size()); }
    int frameDelayMs() const { return m_delayMs; }
    QSize size() const { return QSize(m_width, m_height); }

    // Show frame i (clamped); rebuilds the translation when the palette changed.
    void setFrame(int i);
    int frame() const { return m_frame; }
    void setVisible(bool v);
    void setPosition(const QPoint &p);
    QPoint position() const { return m_sprite->pos; }
    void setZ(int z);
    SpritePtr sprite() const { return m_sprite; }

private:
    void rebuild();

    Stage &m_stage;
    QList<QImage> m_frames;       // indexed frames, each with the palette it was drawn with
    int m_width = 0, m_height = 0, m_delayMs = 70;
    int m_frame = 0;
    int m_paletteVersion = -1;
    Translation m_translation{};
    SpritePtr m_sprite;
};

} // namespace qe
