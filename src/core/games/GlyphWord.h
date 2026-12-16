// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/AnimSprite.h"
#include "shell/Shell.h"

#include <memory>
#include <vector>

namespace qe {

// A word drawn with per-character glyph sprites (spec 06p2 §2): glyph id = base +
// ASCII code; "typed" glyphs are base + 200.
class GlyphWord
{
public:
    // `margin` is subtracted from the box width before centring; `dropUpper` drops the first glyph
    // 5 px when it is an upper-case letter (Penguin Crossing, spec 06p2 §2).
    GlyphWord(Shell &shell, const QString &container, int base, const QString &word, const QPoint &pos, int boxWidth, int spacing, int z,
              int margin = 0, bool dropUpper = false)
        : m_shell(shell), m_container(container), m_base(base), m_word(word), m_spacing(spacing), m_z(z)
    {
        layout(pos, boxWidth, margin, dropUpper);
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
    }
    void move(const QPoint &pos)
    {
        const QPoint delta = pos - m_origin;
        for (auto &g : m_glyphs)
            g->setPosition(g->position() + delta);
        m_origin = pos;
    }
    void setVisible(bool v)
    {
        for (auto &g : m_glyphs)
            g->setVisible(v);
    }
    const QString &word() const { return m_word; }
    int width() const { return m_width; }

private:
    void replace(int i, int id)
    {
        const QPoint p = m_glyphs[size_t(i)]->position();
        const QByteArray flc = m_shell.assets().data(m_container, id + m_word[i].unicode());
        m_glyphs[size_t(i)] = std::make_unique<AnimSprite>(m_shell.stage(), flc, p, m_z);
        m_glyphs[size_t(i)]->setVisible(true);
    }

    void layout(const QPoint &pos, int boxWidth, int margin, bool dropUpper)
    {
        m_origin = pos;
        std::vector<QByteArray> data;
        int width = 0;
        for (const QChar c : m_word) {
            data.push_back(m_shell.assets().data(m_container, m_base + c.unicode()));
        }
        std::vector<std::unique_ptr<AnimSprite>> tmp;
        for (const QByteArray &d : data) {
            auto g = std::make_unique<AnimSprite>(m_shell.stage(), d, QPoint(0, 0), m_z);
            width += g->size().width() + m_spacing;
            tmp.push_back(std::move(g));
        }
        width = qMax(0, width - m_spacing);
        m_width = width;
        int x = pos.x() + qMax(0, (boxWidth - margin - width) / 2);
        bool first = true;
        for (auto &g : tmp) {
            const bool drop = first && dropUpper && m_word[0].isUpper();
            first = false;
            g->setPosition(QPoint(x, pos.y() + (drop ? 5 : 0)));
            g->setVisible(true);
            x += g->size().width() + m_spacing;
            m_glyphs.push_back(std::move(g));
        }
        m_typed.assign(m_glyphs.size(), false);
    }

    Shell &m_shell;
    QString m_container;
    int m_base;
    QString m_word;
    int m_spacing, m_z;
    int m_width = 0;
    QPoint m_origin;
    std::vector<std::unique_ptr<AnimSprite>> m_glyphs;
    std::vector<bool> m_typed;
};

} // namespace qe
