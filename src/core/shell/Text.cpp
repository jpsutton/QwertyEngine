// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Text.h"

#include <QFontDatabase>
#include <QPainter>

namespace qe {

namespace {

QString firstInstalled(const QStringList &candidates)
{
    const QStringList families = QFontDatabase::families();
    for (const QString &c : candidates) {
        for (const QString &f : families) {
            if (f.compare(c, Qt::CaseInsensitive) == 0)
                return f;
        }
    }
    return QString();
}

QFont make(const QStringList &candidates, QFont::StyleHint hint, int pixelSize, bool bold, bool fixed)
{
    QFont f;
    const QString family = firstInstalled(candidates);
    if (!family.isEmpty())
        f.setFamily(family);
    else if (fixed)
        f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setStyleHint(hint);
    f.setFixedPitch(fixed);
    f.setPixelSize(pixelSize);
    f.setBold(bold);
    f.setHintingPreference(QFont::PreferFullHinting);
    return f;
}

const QStringList kSerif = {QStringLiteral("Times New Roman"), QStringLiteral("Liberation Serif"), QStringLiteral("Tinos"),
                            QStringLiteral("DejaVu Serif"), QStringLiteral("Noto Serif")};
const QStringList kSans = {QStringLiteral("Arial"), QStringLiteral("Liberation Sans"), QStringLiteral("Arimo"),
                           QStringLiteral("DejaVu Sans"), QStringLiteral("Noto Sans")};
const QStringList kMono = {QStringLiteral("Courier New"), QStringLiteral("Liberation Mono"), QStringLiteral("Cousine"),
                           QStringLiteral("DejaVu Sans Mono"), QStringLiteral("Noto Sans Mono")};

} // namespace

QFont Fonts::font(int slot)
{
    switch (slot) {
    case TypingSmall:
        return make(kMono, QFont::Monospace, 13, true, true); // 0.6 em advance: 8 px cells
    case TypingLarge:
        return make(kMono, QFont::Monospace, 17, true, true); // 10 px cells
    case Dialog:
        return make(kSerif, QFont::Serif, 12, false, false);
    case DialogLarge:
        return make(kSerif, QFont::Serif, 18, false, false);
    case Arial:
        return make(kSans, QFont::SansSerif, 12, false, false);
    case ArialBold:
        return make(kSans, QFont::SansSerif, 12, true, false);
    case FixedBold:
    default:
        return make(kMono, QFont::Monospace, 13, true, true);
    }
}

int Fonts::typingCellWidth(int slot)
{
    return slot == TypingLarge ? 10 : 8;
}

int Fonts::typingCellHeight(int slot)
{
    return slot == TypingLarge ? 18 : (slot == FixedBold ? 14 : 16);
}

QImage renderText(const QString &text, const QSize &size, const QFont &font, const QColor &color, int flags)
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setFont(font);
    p.setPen(color);
    p.drawText(QRect(QPoint(0, 0), size), flags, text);
    return img;
}

SpritePtr spriteFromImage(const QImage &argb, const QPoint &pos, int z)
{
    auto s = std::make_shared<Sprite>();
    s->image = argb.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    s->source = s->image.rect();
    s->pos = pos;
    s->z = z;
    return s;
}

SpritePtr makeTextSprite(const QString &text, const QRect &rect, const QFont &font, const QColor &color, int z, int flags)
{
    return spriteFromImage(renderText(text, rect.size(), font, color, flags), rect.topLeft(), z);
}

} // namespace qe
