// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/TypingSession.h"

namespace qe {

void TypingSession::start(const Config &config)
{
    m_cfg = config;
    m_position = 0;
    m_keystrokes = m_errors = m_correct = 0;
    m_started = false;
    m_first = m_last = 0;
    m_typedRow.clear();
    m_pendingWrong = QChar();
    m_typed.clear();
    m_intervals.clear();
}

bool TypingSession::backspaceAllowed() const
{
    return m_position > 0 && m_cfg.backspaceSetting && !m_cfg.placement && !m_cfg.intro;
}

quint32 TypingSession::elapsedMs() const
{
    return m_started && m_last > m_first ? quint32(m_last - m_first) : 0;
}

void TypingSession::shiftTimes(qint64 pausedMs)
{
    if (!m_started)
        return;
    m_first += pausedMs;
    m_last += pausedMs;
}

TypingSession::Outcome TypingSession::key(ushort k, qint64 t)
{
    Outcome out;
    // Only printable characters, CR and Backspace are keystrokes of the lesson.
    if (k != 8 && k != 13 && (k < 32 || k == 127))
        return out;
    out.accepted = true;
    if (m_keystrokes == 0 && !m_started) {
        m_first = t;
        m_started = true;
        m_last = t;
    }
    const QChar want = expected();
    QChar typedKey(k);
    // Ten-key mode: Enter and space are interchangeable.
    if (m_cfg.mode == 1 && want.isNull() == false) {
        if (want == QLatin1Char(' ') && k == 13)
            typedKey = QLatin1Char(' ');
        else if (want == QLatin1Char('\r') && k == ' ')
            typedKey = QLatin1Char('\r');
    }
    const bool backspace = k == 8;
    if (!backspace)
        ++m_keystrokes;
    const bool isCorrect = !backspace && typedKey == want;
    if (isCorrect)
        ++m_correct;
    if (!backspace && !isCorrect) {
        ++m_errors;
        out.error = true;
    }

    if (backspace) {
        if (m_keystrokes > 0)
            --m_keystrokes;
        if (backspaceAllowed()) {
            --m_position;
            m_typedRow.chop(1);
        }
        m_pendingWrong = QChar();
    } else if (!isCorrect && m_cfg.restartWord && want != QLatin1Char(' ')) {
        // Move back to just after the space before the current word.
        int p = m_position;
        while (p > 0 && m_cfg.text[p - 1] != QLatin1Char(' '))
            --p;
        m_position = p;
        m_typedRow.truncate(p);
        m_pendingWrong = QChar();
    } else if (!m_cfg.stopOnError || isCorrect) {
        m_typedRow.append(typedKey);
        ++m_position;
        m_pendingWrong = QChar();
    } else {
        m_pendingWrong = typedKey; // a wrong key that does not advance
    }

    m_typed.append(k);
    m_intervals.append(m_typed.size() == 1 ? 300 : int(t - m_last));
    m_last = t;

    if (m_position >= m_cfg.text.size())
        out.end = End::Completed;
    else if (m_errors > quint32(m_cfg.errorLimit))
        out.end = End::TooManyErrors;
    return out;
}

} // namespace qe
