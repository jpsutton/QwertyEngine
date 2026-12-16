// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace qe {

// Scoring formulas of spec 04 §9.1, §9.3, §9.4, §6.6.

inline double accuracyFraction(quint32 total, quint32 errors)
{
    return total == 0 ? 0.0 : double(total - std::min(errors, total)) / double(total);
}

// Rounded, with the clamps: never 100 with errors, never 0 while something was right.
inline int accuracyPercent(quint32 total, quint32 errors)
{
    int p = int(accuracyFraction(total, errors) * 100.0 + 0.5);
    if (p == 100 && errors > 0)
        p = 99;
    if (p == 0 && errors < total)
        p = 1;
    return p;
}

// Truncated, without the clamps: what pass/fail and progression use.
inline int accuracyTruncated(quint32 total, quint32 errors)
{
    return int(accuracyFraction(total, errors) * 100.0);
}

// Words (5 characters) or keys per minute; unsigned 32-bit arithmetic.
inline quint32 typingSpeed(int mode, quint32 chars, quint32 ms)
{
    if (ms == 0)
        return 0;
    return quint32((quint64(chars) * 60000ull) / (quint64(ms) * (mode == 1 ? 1u : 5u)));
}

inline quint32 adjustedSpeed(quint32 speed, double fraction)
{
    return quint32(double(speed) * fraction + 0.5);
}

// Mavis' feedback rating 0..3 (spec 04 §9.3). `strictness` is the stored value (0).
inline int feedbackRating(int level, int accuracyGoal, int accuracyPct, int lessonGoal, int grossSpeed, int strictness = 0)
{
    int g = accuracyGoal;
    int v = accuracyPct;
    if (level == 2) {
        g = (accuracyGoal * 80) / 100 + (lessonGoal * 20) / 100;
        v = (accuracyPct * 80) / 100 + (grossSpeed * 20) / 100;
    }
    if (v >= g + (g - 100) / 2)
        return strictness == 0 ? 2 : 3;
    if (v >= g - (g - 100) / 15)
        return 2;
    if (v >= g - (g - 100) / 4)
        return strictness == 2 ? 2 : 1;
    return strictness == 2 ? 2 : 0;
}

// The adaptive lesson goal after a scored lesson (spec 04 §9.4). `recentAdjusted` is
// the adjusted speed of the rolling sums of the last five results.
inline int adaptLessonGoal(int goal, int recentAdjusted, int level, int mode, int requiredSpeed)
{
    static const int floorTyping[3] = {20, 30, 40};
    static const int floorTenKey[3] = {100, 150, 200};
    const int F = (mode == 1 ? floorTenKey : floorTyping)[std::clamp(level, 0, 2)];
    const int original = goal;
    if (recentAdjusted > original * 1.1 && recentAdjusted > F)
        goal = std::max(int(goal * 1.1), F);
    if (recentAdjusted < original * 0.9)
        goal = std::max(int(goal * 0.9), int(F * 0.9));
    return std::max(goal, requiredSpeed);
}

// Time limit of a curriculum lesson in seconds (spec 04 §6.6).
inline int curriculumTimeLimit(int textLength, int mode, int lessonGoal)
{
    if (lessonGoal <= 0)
        return 3599;
    const double units = double(textLength) / (mode == 1 ? 1.0 : 5.0);
    return int(units / double(lessonGoal) * 1.7 * 60.0);
}

// Game Hall time limit (spec 04 §16.4): factor 2 instead of 1.7.
inline int gameTimeLimit(int textLength, int mode, int speedGoal)
{
    if (speedGoal <= 0)
        return 0;
    const double units = double(textLength) / (mode == 1 ? 1.0 : 5.0);
    return int(units / double(speedGoal) * 2.0 * 60.0);
}

// Placement result index from the number of sections passed (spec 04 §7).
inline int placementIndex(int sectionsPassed)
{
    switch (sectionsPassed) {
    case 2: return 1;
    case 3: return 2;
    case 4: return 3;
    case 5: return 4;
    case 6: return 5;
    case 7: return 6;
    case 8:
    case 9: return 7;
    default: return 0;
    }
}

} // namespace qe
