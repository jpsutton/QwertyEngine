// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/AnimSprite.h"
#include "shell/Shell.h"

#include <memory>
#include <vector>

namespace qe {

// A word drawn with per-character glyph sprites (spec 06p2 §2): glyph id = base + ASCII
// code; "typed" glyphs are base + 200.
class GlyphWord
{
public:
    // The Creature Lab widget: the run is centred in `boxWidth` (offset = (box − margin − run)/2,
    // clamped to 0), all glyphs at y = pos.y.
    GlyphWord(Shell &shell, const QString &container, int base, const QString &word, const QPoint &pos, int boxWidth, int spacing, int z,
              int margin = 0)
        : m_shell(shell), m_container(container), m_base(base), m_word(word), m_spacing(spacing), m_z(z), m_box(boxWidth), m_margin(margin)
    {
        create(int(word.size()));
        place(pos);
    }

    // The Penguin Crossing widget (spec 06p2 §3.6): `plate` is the iceberg's top-left and
    // `plateWidth` its width. Glyph tops are plate y + 30; a word shorter than 9 letters is
    // re-centred after every key, a longer one is placed once.
    static std::unique_ptr<GlyphWord> forIceberg(Shell &shell, const QString &container, int base, const QString &word, const QPoint &plate,
                                                 int plateWidth, int z)
    {
        const int len = int(word.size());
        const int box = len >= 9 ? plateWidth + (len - 9) * 11 : plateWidth;
        std::unique_ptr<GlyphWord> w(new GlyphWord(shell, container, base, word, 5, z, box));
        w->m_penguin = true;
        w->m_plateWidth = plateWidth;
        w->m_yOffset = 30;
        w->m_margin = len >= 9 ? 20 : 0;
        w->create(qMin(len, box / 13 + 1));
        w->m_fixedOffset = len >= 9;
        w->place(plate);
        return w;
    }

    void setTyped(int count)
    {
        for (int i = 0; i < int(m_glyphs.size()); ++i) {
            const bool typed = i < count;
            if (typed != m_typed[size_t(i)]) {
                m_typed[size_t(i)] = typed;
                replace(i, m_base + (typed ? 200 : 0));
            }
        }
        place(m_origin);
    }
    // Follow the plate (or move the whole word).
    void move(const QPoint &pos) { place(pos); }
    void setVisible(bool v)
    {
        for (auto &g : m_glyphs)
            g->setVisible(v);
    }
    const QString &word() const { return m_word; }
    int width() const { return m_width; }

private:
    GlyphWord(Shell &shell, const QString &container, int base, const QString &word, int spacing, int z, int box)
        : m_shell(shell), m_container(container), m_base(base), m_word(word), m_spacing(spacing), m_z(z), m_box(box)
    {
    }

    void replace(int i, int id)
    {
        const QPoint p = m_glyphs[size_t(i)]->position();
        const QByteArray flc = m_shell.assets().data(m_container, id + m_word[i].unicode());
        m_glyphs[size_t(i)] = std::make_unique<AnimSprite>(m_shell.stage(), flc, p, m_z);
        m_glyphs[size_t(i)]->setVisible(true);
    }

    void create(int count)
    {
        m_glyphs.clear();
        m_typed.assign(size_t(count), false);
        for (int i = 0; i < count; ++i) {
            auto g = std::make_unique<AnimSprite>(m_shell.stage(), m_shell.assets().data(m_container, m_base + m_word[i].unicode()), QPoint(0, 0), m_z);
            g->setVisible(true);
            m_glyphs.push_back(std::move(g));
        }
    }

    // Lay the glyphs out from the origin (the box's / plate's top-left).
    void place(const QPoint &origin)
    {
        m_origin = origin;
        int run = 0;
        for (const auto &g : m_glyphs)
            run += g->size().width() + m_spacing;
        run = qMax(0, run - m_spacing);
        m_width = run;
        int offset;
        if (m_penguin && m_fixedOffset) {
            if (!m_offsetSet) {
                m_offset = qMax(0, (m_box - m_margin - run) / 2);
                m_offsetSet = true;
            }
            offset = m_offset;
        } else if (m_penguin) {
            offset = (m_plateWidth - run) / 2; // not clamped
        } else {
            offset = qMax(0, (m_box - m_margin - run) / 2);
        }
        int x = origin.x() + offset;
        for (auto &g : m_glyphs) {
            g->setPosition(QPoint(x, origin.y() + m_yOffset));
            x += g->size().width() + m_spacing;
        }
    }

    Shell &m_shell;
    QString m_container;
    int m_base;
    QString m_word;
    int m_spacing, m_z;
    int m_box = 0, m_margin = 0, m_plateWidth = 0, m_yOffset = 0, m_offset = 0, m_width = 0;
    bool m_penguin = false, m_fixedOffset = false, m_offsetSet = false;
    QPoint m_origin;
    std::vector<std::unique_ptr<AnimSprite>> m_glyphs;
    std::vector<bool> m_typed;
};

} // namespace qe
