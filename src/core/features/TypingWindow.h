// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Stage.h"
#include "lessons/KeyMap.h"

#include <QRect>
#include <QString>
#include <QStringList>
#include <QVector>

namespace qe {

// The multi-line typing window of the lesson screen (spec 04 §6.2): the lesson text
// with the typed characters under it (Standard) or over it (Overstrike), blue when
// right and red when wrong, a caret, word wrap, and scrolling.
class TypingWindow
{
public:
    struct Options {
        QRect rect = QRect(112, 22, 412, 278);
        int fontSlot = 0;          // 0 small (8x16 cells), 1 large (10x18)
        bool overstrike = false;
        bool hiddenText = false;   // transcription / dictation: the lesson text is not drawn
        bool showCaret = true;
        bool eolOn = true;         // automatic word wrap; off: the wrapping space is typed as Enter
        int z = 50;
    };

    struct Line {
        int start = 0;
        int end = 0;               // exclusive
    };

    TypingWindow(Stage &stage, const Options &options);
    ~TypingWindow();

    // Lay out `text`; returns the text to type: with EOL off every space at which a
    // line wraps becomes an Enter.
    QString setText(const QString &text);
    // Redraw for the session state.
    void update(int position, const QString &typedRow, QChar pendingWrong);
    void setVisible(bool v);
    void clearDisplay();
    // The caret blinks: the runner toggles it.
    void setCaretOn(bool on);

    int charsPerLine() const;
    int visibleLines() const;
    const QVector<Line> &lines() const { return m_lines; }
    SpritePtr sprite() const { return m_sprite; }

    // Wrapping of `text` into lines of at most `width` characters.
    static QVector<Line> wrap(const QString &text, int width);

private:
    int cursorLine(int position) const;
    bool m_caretOn = true, m_blinkRedraw = false;
    int m_lastPosition = 0;
    QString m_lastTyped;
    QChar m_lastPending;

    Stage &m_stage;
    Options m_o;
    QString m_text;
    QVector<Line> m_lines;
    int m_first = 0;
    SpritePtr m_sprite;
};

// The window of INTRO lessons and Keys & Fingers (spec 04 §6.4): which key to press
// and which finger types it.
struct KeyGuideTexts {
    QStringList list9005;   // Lesson.res 9005
    QString str41258;       // exe strings used in the sentence
    QString str15, str16;
    QString str59, str60, str61, str62; // Tab and Backspace wordings
    QString str41253, str41254;         // a character without a standard key location
};

// `key` is the character to press (Enter as '\r'); `fingerWording` selects the Keys &
// Fingers wording; `tryAgain` shows the red "Try again." line. 10-key: space is Enter.
QImage renderKeyGuide(const KeyGuideTexts &t, QChar key, bool fingerWording, bool tryAgain, KeyMap::Kind keyboard, const QSize &size,
                      int fontSlot);

} // namespace qe
