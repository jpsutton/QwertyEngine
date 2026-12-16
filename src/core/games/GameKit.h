// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "games/Game.h"

#include <QFile>
#include <QPainter>

namespace qe {
namespace gamekit {

// A bitmap placed on the stage (labels painted on a background).
inline SpritePtr bitmapSprite(Shell &shell, int mavisId, const QPoint &pos, int z = 1)
{
    const Bitmap bm = shell.assets().mavis(mavisId);
    if (bm.isNull())
        return nullptr;
    SpritePtr s = makeBitmapSprite(bm, shell.stage().palette());
    s->pos = pos;
    s->z = z;
    s->passThrough = true;
    shell.stage().add(s);
    return s;
}

// A loose Content/ FLC played as an animation object.
inline QByteArray contentFlc(Shell &shell, const QString &name)
{
    QFile f(shell.install().contentFile(name));
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

// Windshield / window splats (spec 06p1 §1.3 "Splat"): the n-th wrong key shows the
// n-th splat at a random point.
class Splats
{
public:
    Splats(Shell &shell, std::vector<std::unique_ptr<GameObj>> &store, const std::vector<int> &animIds, int count,
           const QRect &box, int z, int firstThreshold, int rejectK = -1)
        : m_shell(shell), m_box(box), m_firstThreshold(firstThreshold), m_rejectK(rejectK)
    {
        for (int i = 0; i < count; ++i) {
            const QByteArray flc = shell.assets().data(QStringLiteral("anim.res"), animIds[size_t(i) % animIds.size()]);
            auto o = std::make_unique<GameObj>(shell, flc, GameObj::Kind::OneShot, z, 100);
            o->setVisible(false);
            m_splats.push_back(o.get());
            store.push_back(std::move(o));
        }
    }
    void wrongKey(Rand &rng)
    {
        ++m_errors;
        for (size_t i = 0; i < m_splats.size(); ++i) {
            if (m_errors == m_firstThreshold + int(i) && m_splats[i]->valid()) {
                int x, y;
                int guard = 0;
                do {
                    x = rng.range(m_box.left(), m_box.right());
                    y = rng.range(m_box.top(), m_box.bottom());
                } while (m_rejectK >= 0 && !(x <= m_rejectK || y < m_rejectK) && ++guard < 100);
                // The splat plays once and holds its last frame; the first FLCs carry a bogus frame
                // time, so the last frame is shown at once instead of waiting for it.
                m_splats[i]->setPos(x, y);
                m_splats[i]->setFrame(m_splats[i]->frameCount() - 1);
                m_splats[i]->setVisible(true);
                m_splats[i]->stop();
            }
        }
    }
    void reset()
    {
        m_errors = 0;
        for (GameObj *s : m_splats) {
            s->setVisible(false);
            s->stop();
        }
    }

private:
    Shell &m_shell;
    QRect m_box;
    int m_firstThreshold;
    int m_rejectK;
    int m_errors = 0;
    std::vector<GameObj *> m_splats;
};

// Text field sprite (a readout): green text on black.
class Readout
{
public:
    Readout(Shell &shell, const QRect &rect, const QFont &font, int z = 70) : m_shell(shell), m_rect(rect), m_font(font)
    {
        m_sprite = std::make_shared<Sprite>();
        m_sprite->pos = rect.topLeft();
        m_sprite->z = z;
        m_sprite->passThrough = true;
        shell.stage().add(m_sprite);
        set(QStringLiteral("0"));
    }
    ~Readout() { m_shell.stage().remove(m_sprite); }
    void set(const QString &text)
    {
        QImage img(m_rect.size(), QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::black);
        QPainter p(&img);
        p.setFont(m_font);
        p.setPen(QColor(0, 255, 0));
        p.drawText(QRect(QPoint(0, 0), m_rect.size()), Qt::AlignLeft | Qt::AlignTop, text);
        p.end();
        m_sprite->image = img;
        m_sprite->source = img.rect();
        m_shell.stage().touch();
    }
    void setVisible(bool v)
    {
        m_sprite->visible = v;
        m_shell.stage().touch();
    }

private:
    Shell &m_shell;
    QRect m_rect;
    QFont m_font;
    SpritePtr m_sprite;
};

} // namespace gamekit
} // namespace qe
