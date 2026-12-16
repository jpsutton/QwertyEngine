// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "lessons/ItemBuilder.h"

#include <QStringList>
#include <QVector>

namespace qe {

class Session;

// How a lesson ended and what was typed (spec 04 §9.2).
struct LessonResult {
    enum class End { Completed, TimeExpired, TooManyErrors, Quit };
    End end = End::Completed;
    quint32 keystrokes = 0;
    quint32 errors = 0;
    quint32 chars = 0;        // position reached in the text
    quint32 elapsedMs = 0;
    QVector<ushort> typed;
    QVector<int> intervals;
    bool placement = false;
    int appMode = 0;          // 0 course, 1 practice, 2 game hall, 3 designer
};

struct Evaluation {
    int outcome = 2;          // spec 04 §9.2 outcome codes
    int rating = 0;
    int accuracyPct = 0;      // rounded, clamped (display)
    int accuracyTrunc = 0;    // truncated (progression)
    int grossSpeed = 0;
    int adjustedSpeed = 0;
    QString text;             // what Mavis says in the panel
    int voiceId = 0;          // a Sound.res id to play, 0 for none
    bool goalAchieved = false;
    bool tooManyFailures = false;
    bool promoted = false;
};

// Everything that happens when a lesson ends: key analysis, recording, goal
// adjustment, course progression, recent-lesson list and Mavis' text (spec 04
// §8-§10, spec 05 §7.1). Mutates the session's user record and course.
Evaluation evaluateLesson(Session &session, LessonItem &item, const LessonResult &result);

// Mavis' score text for a finished lesson (spec 04 §9.3).
QString feedbackText(Session &session, const LessonItem &item, const Evaluation &e, int errors);

} // namespace qe
