// SPDX-License-Identifier: GPL-3.0-or-later
#include "gfx/AnimSprite.h"

namespace qe {

AnimSprite::AnimSprite(Stage &stage, const QByteArray &data, const QPoint &pos, int z) : m_stage(stage)
{
    FlcDecoder d;
    if (d.load(data)) {
        m_width = d.width();
        m_height = d.height();
        m_delayMs = d.frameDelayMs();
        while (!d.atEnd()) {
            if (!d.nextFrame())
                break;
            m_frames.append(d.image().copy());
        }
    }
    m_sprite = std::make_shared<Sprite>();
    m_sprite->image = QImage(qMax(1, m_width), qMax(1, m_height), QImage::Format_ARGB32_Premultiplied);
    m_sprite->image.fill(Qt::transparent);
    m_sprite->source = m_sprite->image.rect();
    m_sprite->pos = pos;
    m_sprite->z = z;
    m_sprite->visible = false;
    m_sprite->passThrough = true;
    m_stage.add(m_sprite);
    if (valid())
        setFrame(0);
}

AnimSprite::~AnimSprite()
{
    m_stage.remove(m_sprite);
}

void AnimSprite::rebuild()
{
    if (m_frames.isEmpty())
        return;
    const Palette own = paletteOf(m_frames.first());
    m_translation = nearestTranslation(own, m_stage.palette());
    m_paletteVersion = m_stage.paletteVersion();
}

void AnimSprite::setFrame(int i)
{
    if (m_frames.isEmpty())
        return;
    m_frame = qBound(0, i, int(m_frames.size()) - 1);
    if (m_paletteVersion != m_stage.paletteVersion())
        rebuild();
    m_sprite->image = remapFrame(m_frames[m_frame], m_translation, m_stage.palette());
    m_sprite->source = m_sprite->image.rect();
    m_stage.touch();
}

void AnimSprite::setVisible(bool v)
{
    if (v && m_paletteVersion != m_stage.paletteVersion())
        setFrame(m_frame);
    m_sprite->visible = v;
    m_stage.touch();
}

void AnimSprite::setPosition(const QPoint &p)
{
    m_sprite->pos = p;
    m_stage.touch();
}

void AnimSprite::setZ(int z)
{
    m_sprite->z = z;
    m_stage.resort();
}

} // namespace qe
