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
                for (int i = start + width - 1; i > start; --i) {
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
        int typedRowY = m_o.overstrike ? top : top + (m_o.hiddenText ? 0 : ch);
        if (m_o.hiddenText)
            typedRowY = top;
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
                p.fillRect((col + 1) * cw, typedRowY + ch - 1, cw, 4, black);
            }
        }
        if (position == m_text.size() && m_first + v == m_lines.size() - 1 && m_o.showCaret) {
            const int col = line.end - line.start;
            if (m_caretOn)
                p.fillRect((col + 1) * cw, typedRowY + ch - 1, cw, 4, black);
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
    const int cw = Fonts::typingCellWidth(fontSlot) + 1; // characters are placed one by one
    const int ch = Fonts::typingCellHeight(fontSlot);
    auto entry = [&](int i) { return i >= 0 && i < t.list9005.size() ? t.list9005[i] : QString(); };

    // Draw a run of text char by char; `blueFrom..blueTo` is drawn in blue.
    auto drawRun = [&](int x, int y, const QString &s, const QColor &color) {
        p.setPen(color);
        for (const QChar c : s) {
            p.drawText(QRect(x, y, cw, ch), Qt::AlignCenter, QString(c));
            x += cw;
        }
        return x;
    };

    if (tryAgain) {
        const QString msg = entry(0);
        drawRun((size.width() - int(msg.size()) * cw) / 2, 56, msg, QColor(255, 0, 0));
    }

    const KeyMap &map = KeyMap::get(keyboard);
    QString label;
    if (key == QLatin1Char('\r') || key == QLatin1Char('\n'))
        label = entry(17);
    else if (key == QLatin1Char(' '))
        label = entry(16);
    else
        label = QString(key);

    const KeyInfo *info = map.find(key.unicode());
    if (key == QLatin1Char('\t') || key == QChar(8)) {
        const QString s = key == QLatin1Char('\t') ? (fingerWording ? t.str60 : t.str59) : (fingerWording ? t.str62 : t.str61);
        drawRun((size.width() - int(s.size()) * cw) / 2, 100, s, Qt::black);
        p.end();
        return img;
    }

    // The lesson window (412 x 278): two lines 16 px apart, the block a little above the middle;
    // the first line is justified over 354 px starting at x 15 (extra width goes into the gaps).
    const bool lessonWindow = size.width() >= 400 && size.height() > 100;
    const int y1 = lessonWindow ? (size.height() - 2 * ch) / 2 - 4 : 100;
    // Part 1: "Press the <key> key." (lesson wording) or the Keys & Fingers wording.
    const QString lead = entry(fingerWording ? 2 : 1);
    const QString tail = fingerWording ? (QStringLiteral(", ") + t.str16) : (QStringLiteral(". ") + t.str15);
    const int total1 = int(lead.size() + label.size() + t.str41258.size() + tail.size());
    int x = qMax(0, (size.width() - total1 * cw) / 2);
    if (lessonWindow) {
        const QString all = lead + label + t.str41258 + tail;
        const int spaces = int(all.count(QLatin1Char(' ')));
        const int natural = int(all.size()) * cw;
        const int width = 354;
        const int extra = (spaces > 0 && natural < width) ? width - natural : 0;
        int gapLeft = extra, spacesLeft = spaces;
        int cx = 15;
        const int labelStart = int(lead.size()), labelEnd = labelStart + int(label.size());
        for (int i = 0; i < all.size(); ++i) {
            p.setPen(i >= labelStart && i < labelEnd ? QColor(0, 0, 255) : Qt::black);
            p.drawText(QRect(cx, y1, cw, ch), Qt::AlignCenter, QString(all[i]));
            cx += cw;
            if (all[i] == QLatin1Char(' ') && spacesLeft > 0) {
                const int add = gapLeft / spacesLeft;
                cx += add;
                gapLeft -= add;
                --spacesLeft;
            }
        }
    } else {
        x = drawRun(x, y1, lead, Qt::black);
        x = drawRun(x, y1, label, QColor(0, 0, 255));
        x = drawRun(x, y1, t.str41258, Qt::black);
        drawRun(x, y1, tail, Qt::black);
    }

    // Part 2: the finger and hand, and the Shift key when the character needs it.
    if (info) {
        const int f = info->finger;
        const int fingerIndex = 9 + (f >= 5 ? 9 - f : f);
        QString part2 = entry(fingerIndex) + entry(4) + entry(info->hand ? 15 : 14) + entry(5);
        if (info->shift && key != QLatin1Char('`'))
            part2 += entry(6) + entry(15 - info->hand) + entry(7);
        part2 += entry(8);
        drawRun(qMax(0, (size.width() - int(part2.size()) * cw) / 2), y1 + ch, part2, Qt::black);
    }
    p.end();
    return img;
}

} // namespace qe
