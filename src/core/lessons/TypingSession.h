// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QVector>

namespace qe {

// The judging of keystrokes (spec 04 §10.2): position, counters and timing of one
// typed lesson. No display; the typing windows draw from its state.
class TypingSession
{
public:
    struct Config {
        QString text;
        int mode = 0;                 // 1: Enter and space are interchangeable
        bool stopOnError = false;     // F0: the cursor stays on a wrong key
        bool restartWord = false;     // F3: a wrong key moves back to the start of the word
        bool backspaceSetting = true; // the user's Backspace On/Off
        bool placement = false;       // Backspace is disabled
        bool intro = false;           // ... and in INTRO lessons
        int errorLimit = 231;
    };

    enum class End { None, Completed, TooManyErrors };

    struct Outcome {
        bool accepted = false;  // the key was a keystroke of the lesson
        bool error = false;     // a wrong key (play the error sound)
        End end = End::None;
    };

    void start(const Config &config);
    const Config &config() const { return m_cfg; }
    // Replace the text without resetting the counters (Creature Lab builds its target on the fly).
    void setText(const QString &text) { m_cfg.text = text; }

    // A key at time `t` (ms): printable characters, CR (13) and Backspace (8).
    Outcome key(ushort k, qint64 t);

    // The character expected next, or 0 at the end of the text.
    QChar expected() const { return m_position < m_cfg.text.size() ? m_cfg.text[m_position] : QChar(); }
    int position() const { return m_position; }
    quint32 keystrokes() const { return m_keystrokes; }
    quint32 errors() const { return m_errors; }
    quint32 correct() const { return m_correct; }
    bool started() const { return m_started; }
    // What each lesson position holds: the key typed there (the wrong key shows until
    // it is replaced), and the key of a wrong press that did not advance.
    const QString &typedRow() const { return m_typedRow; }
    QChar pendingWrong() const { return m_pendingWrong; }

    // Time from the first to the last keystroke, minus paused time (ms).
    quint32 elapsedMs() const;
    // Any character message except NUL and Esc arms the clock before non-printables are dropped (spec 04 §6.6).
    void startClock(qint64 t) { if (!m_started) { m_started = true; m_first = m_last = t; } }
    // Milliseconds from the first keystroke up to time `t` (0 before the first key).
    quint32 elapsedAt(qint64 t) const { return m_started && t > m_first ? quint32(t - m_first) : 0; }
    // The pause moved both times forward (spec 04 §10.2).
    void shiftTimes(qint64 pausedMs);
    qint64 firstTime() const { return m_first; }
    qint64 lastTime() const { return m_last; }

    // Logs for the mistake analysis.
    const QVector<ushort> &typed() const { return m_typed; }
    const QVector<int> &intervals() const { return m_intervals; }

    bool backspaceAllowed() const;

private:
    Config m_cfg;
    int m_position = 0;
    quint32 m_keystrokes = 0, m_errors = 0, m_correct = 0;
    bool m_started = false;
    qint64 m_first = 0, m_last = 0;
    QString m_typedRow;
    QChar m_pendingWrong;
    QVector<ushort> m_typed;
    QVector<int> m_intervals;
};

} // namespace qe
