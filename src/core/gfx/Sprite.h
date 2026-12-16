// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Palette.h"
#include "res/Dib.h"

#include <QImage>
#include <QPoint>
#include <QRect>

#include <memory>

namespace qe {

// One z-ordered picture on the stage (spec 07 §4.2). The pixels are kept as
// 32-bit premultiplied ARGB, already reconciled with the screen palette by the
// rules of spec 07 §4.2.1; transparent pixels have alpha 0.
class Sprite
{
public:
    QImage image;          // Format_ARGB32_Premultiplied
    QRect source;          // the part of `image` that is shown (a frame of a strip)
    QPoint pos;            // top-left on the 640x480 stage
    int z = 0;
    bool visible = true;
    bool opaque = false;   // backgrounds: every pixel hits and covers
    bool passThrough = false; // never the target of a hit test (labels, overlays)
    bool hitFrame0 = false;   // hit tests read frame 0 of the strip whatever frame is shown (push buttons, spec 03 §8.5)
    // The bitmap this sprite was converted from, so that it can be converted again when the
    // screen palette changes (the original draws raw indices against the current palette).
    std::shared_ptr<const Bitmap> origin;
    bool originTransparent = true;
    int originKey = -2; // see makeBitmapSprite
    bool fixedColours = false; // dialog boards keep their own colour table (spec 07 §4.3)

    QRect rect() const { return QRect(pos, source.size()); }
    // True when stage point `p` lies on a visible, non-transparent pixel.
    bool hits(const QPoint &p) const;
    // Show frame `i` of a vertical strip of frames `frameHeight` tall.
    void setFrame(int i, int frameHeight);
};

using SpritePtr = std::shared_ptr<Sprite>;

// Convert `sprite->origin` again for the screen palette `screen` (no-op without an origin).
void reconvertSprite(Sprite &sprite, const Palette &screen);

// Convert palette indices to colours. Pixels whose index (after `translation`,
// when given and `keyOnTranslated`) or raw value equals `key` become transparent
// (key < 0: nothing is transparent). `colours` supplies the RGB of each index.
QImage colorize(const QImage &indexed, const Translation *translation, const Palette &colours, int key,
                bool keyOnTranslated);

// A background: shown with its own colours, no transparency. The caller makes its
// palette the screen palette.
SpritePtr makeBackground(const QImage &indexed);

// A bitmap sprite as the original adds it to the stage: pixels converted once to
// the screen palette by the nearest-colour rule; the key (first stored pixel) is
// converted with the same table and a pixel is transparent iff its converted value
// equals the converted key. `transparent` false draws it opaque.
// `key`: -2 = the default (transparent when `transparent`, keyed on the bitmap's first stored
// pixel), -1 = opaque, >= 0 = transparent with that raw index as the key (spec 07 §4.2 sprite
// classes: buttons and control parts use key 0, bars and popups are opaque).
SpritePtr makeBitmapSprite(const Bitmap &bitmap, const Palette &screen, bool transparent = true, int key = -2);

// One frame of an animation sprite in "remap mode": the frame's raw indices go
// through the translation (own palette -> screen palette); raw index 0 is
// transparent (spec 07 §4.2.1).
QImage remapFrame(const QImage &indexedFrame, const Translation &translation, const Palette &screen);

} // namespace qe
