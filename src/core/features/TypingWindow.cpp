// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/TypingWindow.h"

#include "shell/Text.h"

#include <QPainter>

namespace qe {

TypingWindow::TypingWindow(Stage &stage, const Options &options) : m_stage(stage), m_o(options)
{
    m_sprite = std::make_shared<Sprite>();
    m_sprite->image = QImage(m_o.rect.size(), QImage::Format_ARGB32_Premultiplied);
    m_sprite->image.fill(Qt::white);
    m_sprite->source = m_sprite->image.rect();
    m_sprite->pos = m_o.rect.topLeft();
    m_sprite->z = m_o.z;
    m_sprite->opaque = true;
    m_stage.add(m_sprite);
}

TypingWindow::~TypingWindow()
{
    m_stage.remove(m_sprite);
}

int TypingWindow::charsPerLine() const
{
    return m_o.rect.width() / Fonts::typingCellWidth(m_o.fontSlot) - 2;
}

int TypingWindow::visibleLines() const
{
    const int cellH = Fonts::typingCellHeight(m_o.fontSlot);
    int rows = m_o.overstrike ? 2 : 3;
    if (m_o.hiddenText)
        --rows;
    const int fit = m_o.rect.height() / (cellH * rows);
    const int cap = m_o.overstrike ? (m_o.fontSlot == 1 ? 8 : 10) : (m_o.fontSlot == 1 ? 5 : 6);
    return qMax(1, qMin(fit, cap));
}

QVector<TypingWindow::Line> TypingWindow::wrap(const QString &text, int width)
{
    QVector<Line> lines;
    const int n = int(text.size());
    int start = 0;
    while (start < n) {
        // A hard break inside the line ends it (the Enter is the last character).
        int end = -1;
        const int limit = qMin(n, start + width);
        for (int i = start; i < limit; ++i) {
            if (text[i] == QLatin1Char('\r') || text[i] == QChar(0x0C)) {
                end = i + 1;
                break;
            }
        }
        if (end < 0) {
            if (n - start <= width) {
                end = n;
            } else {
                // Wrap after the last space that still fits; otherwise break hard.
                int sp = -1;
                // The blank that ends the line may be the character just past the limit (round-7 LW1).
                for (int i = qMin(n - 1, start + width); i > start; --i) {
                    if (text[i] == QLatin1Char(' ')) {
                        sp = i;
                        break;
                    }
                }
                end = sp >= 0 ? sp + 1 : start + width;
            }
        }
        lines.append({start, end});
        start = end;
    }
    if (lines.isEmpty())
        lines.append({0, 0});
    return lines;
}

QString TypingWindow::setText(const QString &text)
{
    m_text = text;
    m_lines = wrap(m_text, charsPerLine());
    if (!m_o.eolOn) {
        // The wrapping space is shown as ¶ and has to be typed as Enter.
        for (const Line &l : std::as_const(m_lines)) {
            if (l.end > l.start && l.end < m_text.size() && m_text[l.end - 1] == QLatin1Char(' '))
                m_text[l.end - 1] = QLatin1Char('\r');
        }
    }
    m_first = 0;
    update(0, QString(), QChar());
    return m_text;
}

int TypingWindow::cursorLine(int position) const
{
    for (int i = 0; i < m_lines.size(); ++i) {
        if (position >= m_lines[i].start && position < m_lines[i].end)
            return i;
    }
    return qMax(0, int(m_lines.size()) - 1);
}

void TypingWindow::clearDisplay()
{
    m_sprite->image.fill(Qt::white);
    m_stage.touch();
}

void TypingWindow::update(int position, const QString &typedRow, QChar pendingWrong)
{
    m_lastPosition = position;
    m_lastTyped = typedRow;
    m_lastPending = pendingWrong;
    if (!m_blinkRedraw)
        m_caretOn = true; // a keystroke restarts the blink
    const int visible = visibleLines();
    const int cur = cursorLine(position);
    // Scroll by one line when the cursor reaches the last visible line.
    while (cur > m_first + visible - 2 && m_first + visible < m_lines.size())
        ++m_first;
    while (cur < m_first)
        --m_first;

    QImage &img = m_sprite->image;
    img.fill(Qt::white);
    QPainter p(&img);
    const QFont font = Fonts::font(m_o.fontSlot);
    p.setFont(font);
    const int cw = Fonts::typingCellWidth(m_o.fontSlot);
    const int ch = Fonts::typingCellHeight(m_o.fontSlot);
    int rows = m_o.overstrike ? 2 : 3;
    if (m_o.hiddenText)
        --rows;
    const QColor black(0, 0, 0), blue(0, 0, 255), red(255, 0, 0);

    auto shown = [](QChar c) { return c == QLatin1Char('\r') ? QChar(0xB6) : c; };
    auto drawCell = [&](int col, int y, QChar c, const QColor &color) {
        if (c == QLatin1Char(' ') || c.isNull())
            return;
        p.setPen(color);
        p.drawText(QRect((col + 1) * cw, y, cw, ch), Qt::AlignCenter, QString(shown(c))); // one cell of margin
    };

    for (int v = 0; v < visible && m_first + v < m_lines.size(); ++v) {
        const Line &line = m_lines[m_first + v];
        const int top = v * rows * ch;
        const int textRow = top;
        // Hidden text keeps the (empty) text row above each typed row (round 9b DIC-R).
        const int typedRowY = m_o.overstrike ? top : top + ch;
        for (int i = line.start; i < line.end; ++i) {
            const int col = i - line.start;
            if (!m_o.hiddenText)
                drawCell(col, textRow, m_text[i], black);
            if (i < typedRow.size()) {
                const bool right = typedRow[i] == m_text[i];
                drawCell(col, typedRowY, typedRow[i], right ? blue : red);
            } else if (i == position && !pendingWrong.isNull()) {
                drawCell(col, typedRowY, pendingWrong, red);
            }
            if (i == position && m_o.showCaret && m_caretOn) {
                p.fillRect((col + 1) * cw, typedRowY + ch - ch / 10, cw, 4, black);
            }
        }
        if (position == m_text.size() && m_first + v == m_lines.size() - 1 && m_o.showCaret) {
            const int col = line.end - line.start;
            if (m_caretOn)
                p.fillRect((col + 1) * cw, typedRowY + ch - ch / 10, cw, 4, black);
        }
    }
    p.end();
    m_stage.touch();
}

void TypingWindow::setCaretOn(bool on)
{
    if (on == m_caretOn)
        return;
    m_caretOn = on;
    m_blinkRedraw = true;
    update(m_lastPosition, m_lastTyped, m_lastPending);
    m_blinkRedraw = false;
}

void TypingWindow::setVisible(bool v)
{
    m_sprite->visible = v;
    m_stage.touch();
}

// ------------------------------------------------------------------ key guide

QImage renderKeyGuide(const KeyGuideTexts &t, QChar key, bool fingerWording, bool tryAgain, KeyMap::Kind keyboard, const QSize &size,
                      int fontSlot)
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::white);
    QPainter p(&img);
    const QFont font = Fonts::font(fontSlot);
    p.setFont(font);
    const QFontMetrics fm(font);
    const int L = Fonts::typingCellHeight(fontSlot);        // line height
    const int A = Fonts::typingCellWidth(fontSlot) + 1;     // advance per character of a token start
    const int W = size.width(), H = size.height();
    const bool large = fontSlot == 1;
    const int m = large ? 4 : 8, x0 = large ? 6 : 12;
    auto entry = [&](int i) { return i >= 0 && i < t.list9005.size() ? t.list9005[i] : QString(); };
    auto lineTop = [&](int n) { return int(H / 2.0 - 1.5 * L + n * L) + (n == 0 ? 1 : 0); }; // the first guide line sits 1 px lower (KF2, round-8)
    auto drawAt = [&](int x, int top, const QString &text, const QColor &color) {
        p.setPen(color);
        p.drawText(QPoint(x, top + (L - fm.height()) / 2 + fm.ascent()), text);
    };
    auto drawCentred = [&](int cx, int top, const QString &text, const QColor &color) {
        p.setPen(color);
        p.drawText(QRect(cx - W, top, 2 * W, L), Qt::AlignHCenter | Qt::AlignVCenter, text);
    };

    // "Try again." from H/5 down, word-wrapped, centred, top-aligned.
    if (tryAgain) {
        p.setPen(QColor(255, 0, 0));
        p.drawText(QRect(0, H / 5, W, H - H / 5), Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, entry(0));
    }

    const KeyMap &map = KeyMap::get(keyboard);
    // The key label string (spec 04 §6.4): two spaces + the character + two spaces for a printable
    // character, "Enter" / "Space" for CR and space, " Tab " / " Backspace " for those keys.
    QString label;
    if (key == QLatin1Char('\r') || key == QLatin1Char('\n'))
        label = entry(17);
    else if (key == QLatin1Char(' '))
        label = entry(16);
    else if (key == QLatin1Char('\t'))
        label = t.str59;
    else if (key == QChar(8))
        label = t.str61;
    else
        label = QStringLiteral("  ") + QString(key) + QStringLiteral("  ");

    const KeyInfo *info = map.find(key.unicode());
    if (!info && key != QLatin1Char('\t') && key != QChar(8) && !t.str41253.isEmpty()) {
        // A character without a standard key location: two fixed lines.
        drawCentred(W / 2, lineTop(0), t.str41253, Qt::black);
        drawCentred(W / 2, lineTop(1), t.str41254, Qt::black);
        p.end();
        return img;
    }

    // The sentence: part 1 + label + exe 41258 + punctuation + part 1b, one more space, then part 2
    // (the finger and hand, and the Shift key when the character needs it).
    const QString lead = entry(fingerWording ? 2 : 1);
    const QString tail = fingerWording ? (QStringLiteral(", ") + t.str16) : (QStringLiteral(".  ") + t.str15);
    QString part2;
    if (key == QLatin1Char('\t')) {
        part2 = t.str60;
    } else if (key == QChar(8)) {
        part2 = t.str62;
    } else if (info) {
        const int f = info->finger;
        const int fingerIndex = 9 + (f >= 5 ? 9 - f : f);
        part2 = entry(fingerIndex) + entry(4) + entry(info->hand ? 15 : 14) + entry(5);
        if (info->shift && key != QLatin1Char('`'))
            part2 += entry(6) + entry(15 - info->hand) + entry(7);
        part2 += entry(8);
    }
    const QString sentence = lead + label + t.str41258 + tail + QLatin1Char(' ') + part2;

    // Tokens, cut repeatedly from the remaining text R: the label string itself (then exactly 5
    // characters are skipped, whatever the label length), else the text up to the next space plus that
    // space (a lone space is a token), else all of R plus one appended space.
    struct Token {
        QString text;
        bool label;
    };
    QList<Token> tokens;
    QString R = sentence;
    while (!R.isEmpty()) {
        if (!label.isEmpty() && R.startsWith(label)) {
            tokens.push_back({label, true});
            R.remove(0, 5);
            continue;
        }
        const int sp = int(R.indexOf(QLatin1Char(' ')));
        if (sp >= 0) {
            tokens.push_back({R.left(sp + 1), false});
            R.remove(0, sp + 1);
        } else {
            tokens.push_back({R + QLatin1Char(' '), false});
            R.clear();
        }
    }

    // Line 0 is drawn token by token with a step of A per character (words look spread out).
    int x = x0;
    int next = 0;
    for (; next < tokens.size(); ++next) {
        const Token &tk = tokens[next];
        if (x + A * int(tk.text.size()) >= W - m)
            break;
        drawAt(x, lineTop(0), tk.text, tk.label ? QColor(0, 0, 255) : QColor(0, 0, 0));
        x += A * int(tk.text.size());
    }
    // Lines 1.. : accumulate; once the pending text (including the token just added) reaches the
    // limit, or the text ends, it is drawn centred, trailing space included.
    QString acc;
    int line = 1;
    for (; next < tokens.size(); ++next) {
        acc += tokens[next].text;
        if (m + A * int(acc.size()) >= W - m || next + 1 == tokens.size()) {
            drawCentred(W / 2 + 1 + m, lineTop(line), acc, Qt::black);
            acc.clear();
            ++line;
        }
    }
    p.end();
    return img;
}

} // namespace qe
