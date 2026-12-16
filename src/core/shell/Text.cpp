// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Text.h"

#include <QFontDatabase>
#include <QFontMetrics>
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

// The original draws text with a fixed line pitch per font slot (spec 08 §6: 14 px for the
// 12-px dialog fonts, 20 px for the 18-px one); the system fonts here differ in height.
static int linePitch(const QFont &font)
{
    switch (font.pixelSize()) {
    case 12: return 14;
    case 18: return 20;
    default: return QFontMetrics(font).lineSpacing();
    }
}

QImage renderText(const QString &text, const QSize &size, const QFont &font, const QColor &color, int flags)
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setFont(font);
    p.setPen(color);

    // Lay the text out line by line (word wrap to the width when asked).
    const int pitch = linePitch(font);
    const QFontMetrics fm(font);
    struct Line {
        QString text;
    };
    QVector<QString> lines;
    const bool wrap = flags & Qt::TextWordWrap;
    for (const QString &para : text.split(QLatin1Char('\n'))) {
        if (!wrap) {
            lines.push_back(para);
            continue;
        }
        QString current;
        const QStringList words = para.split(QLatin1Char(' '));
        for (int i = 0; i < words.size(); ++i) {
            const QString candidate = current.isEmpty() ? words[i] : current + QLatin1Char(' ') + words[i];
            if (!current.isEmpty() && fm.horizontalAdvance(candidate) > size.width()) {
                lines.push_back(current);
                current = words[i];
            } else {
                current = candidate;
            }
        }
        lines.push_back(current);
    }
    const int block = int(lines.size()) * pitch;
    int y = 0;
    if (flags & Qt::AlignVCenter)
        y = block > size.height() ? 0 : (size.height() - block) / 2; // an overflowing block starts at the top
    else if (flags & Qt::AlignBottom)
        y = size.height() - block;
    for (const QString &line : std::as_const(lines)) {
        const int w = fm.horizontalAdvance(line);
        int x = 0;
        if (flags & Qt::AlignHCenter)
            x = (size.width() - w) / 2;
        else if (flags & Qt::AlignRight)
            x = size.width() - w;
        // The text baseline sits so the glyph cell is centred in the pitch.
        const int baseline = y + (pitch - fm.height()) / 2 + fm.ascent();
        p.drawText(QPoint(x, baseline), line);
        y += pitch;
    }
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
