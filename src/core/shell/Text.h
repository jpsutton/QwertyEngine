// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Sprite.h"

#include <QFont>
#include <QImage>
#include <QRect>
#include <QString>

namespace qe {

// The seven fonts the original creates at start-up (spec 03 §1 step 5, 07 §4.5).
// Windows resolved "Courier New Bold" to bold Courier New; here slots 0, 1 and 6
// are mapped explicitly to a bold fixed-pitch face.
class Fonts
{
public:
    enum Slot {
        TypingSmall = 0,   // bold fixed, 8x16 cells
        TypingLarge = 1,   // bold fixed, 10x18 cells
        Dialog = 2,        // Times New Roman, 12 px
        DialogLarge = 3,   // Times New Roman, 18 px
        Arial = 4,         // Arial, 12 px
        ArialBold = 5,     // Arial bold, 12 px
        FixedBold = 6,     // bold fixed, 8x14 cells
    };

    static QFont font(int slot);
    // The advance of one character cell of the typing fonts.
    static int typingCellWidth(int slot);
    static int typingCellHeight(int slot);
};

// Draw `text` into a new transparent image of `rect.size()` with the given font and
// colour (wrapped to the width, aligned by `flags`).
QImage renderText(const QString &text, const QSize &size, const QFont &font, const QColor &color,
                  int flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);

// A sprite from an ARGB image at `pos`.
SpritePtr spriteFromImage(const QImage &argb, const QPoint &pos, int z);

// A text sprite: `text` laid out in `rect` (stage coordinates).
SpritePtr makeTextSprite(const QString &text, const QRect &rect, const QFont &font, const QColor &color, int z,
                         int flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);

} // namespace qe
