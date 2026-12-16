// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "lessons/Curriculum.h"
#include "lessons/KeyAnalysis.h"
#include "lessons/Random.h"
#include "res/IniFile.h"
#include "users/UserRecord.h"

namespace qe {

// Required speed and accuracy per level from `mavis10.ini` (spec 04 §4.1).
struct LessonRequirements {
    std::array<int, 3> speed{10, 20, 25};
    std::array<int, 3> accuracy{50, 60, 70};

    static LessonRequirements fromIni(const IniFile &ini, int ageGroup, int mode);
};

// The course progression of one user (spec 04 §7, §8): which lesson is current, what
// happens after one is completed or skipped, placement, level and known keys.
class Course
{
public:
    Course(const Curriculum &curriculum, UserRecord &user, Rand &rng);

    int mode() const { return m_user.settings.typingMode ? 1 : 0; }
    ModeScript &script() { return m_user.script.mode[size_t(mode())]; }
    const ModeScript &script() const { return m_user.script.mode[size_t(mode())]; }
    ModeUser &mu() { return m_user.user.mode[size_t(mode())]; }
    const ModeUser &mu() const { return m_user.user.mode[size_t(mode())]; }
    bool placementPending() const { return m_user.user.placementPending != 0; }
    void setPlacementPending(bool p) { m_user.user.placementPending = p ? 1 : 0; }
    int level() const { return mu().level; }

    void setRequirements(const LessonRequirements &r) { m_requirements = r; }
    const LessonRequirements &requirements() const { return m_requirements; }
    int requiredSpeed() const { return m_requirements.speed[size_t(level())]; }

    // Course initialisation: placement pending iff chapter and level are both 0.
    void initialise();

    // The record at the current position. Chapter 0 is read as 1 when placement is
    // not pending.
    const CurriculumRecord &current();
    // Called when the lesson screen shows a lesson: sets the level from its tier (not
    // during a detour) and marks its keys known (spec 04 §2.1).
    void enterLesson(const CurriculumRecord &lesson);

    // Known keys (spec 04 §4.3).
    QString knownKeys() const;
    void markKeysKnownThrough(QChar last);
    void markKeysKnown(const QString &keys);
    void setLevel(int level);  // resets the known-key count to the level's value

    // After a lesson is completed or skipped (spec 04 §8.2). `accuracy` is truncated
    // and `speed` is gross. `lastAnalysis` feeds the remedial detour choice.
    void afterLesson(const CurriculumRecord &lesson, int accuracy, int speed, const QVector<quint16> &lastAnalysis);
    // The lesson navigation buttons (spec 04 §8.5).
    void previousLesson();
    // Advanced level: the next lesson is a random exercise (spec 04 §8.3).
    void chooseAdvancedSub();

    // Placement result (spec 04 §7): sets chapter, known keys, goal and level.
    void applyPlacement(int resultIndex);

    // The Goal Assessment id for the five-lesson counter, or 0 (spec 04 §2.1 step 6).
    int goalAssessmentId();

    // Session flags.
    bool promotedIntermediate = false;
    bool promotedAdvanced = false;
    bool tooManyFailures = false;
    // "The last progression step was not a failed quiz": set at the start of every application of
    // afterLesson, cleared by the quiz-fail branch (spec 04 §9.3). Initially set.
    bool lastStepWasNotFailedQuiz = true;

private:
    void startDetour(int chapter);

    const Curriculum &m_curriculum;
    UserRecord &m_user;
    Rand &m_rng;
    LessonRequirements m_requirements;
    int m_goalCounter = 4;
};

} // namespace qe
