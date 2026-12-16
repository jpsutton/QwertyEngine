// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/Course.h"

#include <algorithm>

#include "lessons/TextGen.h"

#include <QRegularExpression>

namespace qe {

LessonRequirements LessonRequirements::fromIni(const IniFile &ini, int ageGroup, int mode)
{
    static const char *groups[3] = {"Youth", "Teens", "Adult"};
    LessonRequirements r;
    if (mode == 1)
        r.speed = {90, 95, 100};
    const QString key = QStringLiteral("LessonReq%1:%2").arg(QLatin1String(groups[qBound(0, ageGroup, 2)]), mode ? QStringLiteral("10KEY") : QStringLiteral("TYPE"));
    const QString value = ini.value(QStringLiteral("Mavis Beacon 10"), key);
    QList<int> numbers;
    static const QRegularExpression digits(QStringLiteral("\\d+"));
    auto it = digits.globalMatch(value);
    while (it.hasNext())
        numbers.append(it.next().captured().toInt());
    if (numbers.size() >= 6) {
        for (int i = 0; i < 3; ++i) {
            r.speed[size_t(i)] = numbers[i * 2];
            r.accuracy[size_t(i)] = numbers[i * 2 + 1];
        }
    }
    // A speed below 1 falls back to 20/30/45 (typing) or 100/150/225 (ten-key).
    for (int i = 0; i < 3; ++i) {
        if (r.speed[size_t(i)] < 1)
            r.speed[size_t(i)] = defaultGoal(i, mode);
    }
    return r;
}

Course::Course(const Curriculum &curriculum, UserRecord &user, Rand &rng)
    : m_curriculum(curriculum), m_user(user), m_rng(rng)
{
    m_requirements = LessonRequirements::fromIni(IniFile(), user.user.ageGroup, mode());
}

void Course::initialise()
{
    setPlacementPending(script().chapter == 0 && level() == 0);
    m_user.script.gameDrift = 0; // every course initialisation resets it (spec 05 §3.4)
}

const CurriculumRecord &Course::current()
{
    if (script().chapter == 0 && !placementPending())
        script().chapter = 1;
    return m_curriculum.record(mode(), script().chapter, script().sub);
}

QString Course::knownKeys() const
{
    return TextGenerator::knownKeys(mode(), mu().knownKeys);
}

void Course::markKeysKnownThrough(QChar last)
{
    const QString order = QString::fromLatin1(mode() ? kTenKeyOrder : kTypingKeyOrder);
    const int at = int(order.indexOf(last));
    if (at >= 0 && at + 1 > mu().knownKeys)
        mu().knownKeys = quint16(at + 1);
}

void Course::markKeysKnown(const QString &keys)
{
    // Every key up to and including the last character of `keys` (by order position).
    const QString order = QString::fromLatin1(mode() ? kTenKeyOrder : kTypingKeyOrder);
    int highest = -1;
    for (const QChar c : keys) {
        const int at = int(order.indexOf(c));
        if (at > highest)
            highest = at;
    }
    if (highest >= 0 && highest + 1 > mu().knownKeys)
        mu().knownKeys = quint16(highest + 1);
}

void Course::setLevel(int level)
{
    static const int typing[3] = {0, 30, 59};
    static const int tenKey[3] = {0, 11, 11};
    level = qBound(0, level, 2);
    if (mu().level == level)
        return;
    mu().level = quint16(level);
    mu().knownKeys = quint16(mode() ? tenKey[level] : typing[level]);
}

void Course::enterLesson(const CurriculumRecord &lesson)
{
    if (!script().detourActive && lesson.valid && lesson.chapter < 200)
        setLevel(int(lesson.tier));
    const bool special = lesson.keys == QLatin1String("diagnostic") || lesson.keys == QLatin1String("advanced");
    if (lesson.valid && !special && lesson.windowType() > 1)
        markKeysKnown(lesson.keys);
}

void Course::startDetour(int chapter)
{
    ModeScript &s = script();
    s.returnChapter = s.chapter;
    s.chapter = quint16(chapter);
    s.detourActive = 1;
}

void Course::afterLesson(const CurriculumRecord &lesson, int accuracy, int speed, const QVector<quint16> &lastAnalysis)
{
    ModeScript &s = script();
    const int lv = level();
    lastStepWasNotFailedQuiz = true;
    if (placementPending())
        return;
    if (!lesson.isQuiz) {
        if (!s.inExtraPractice) {
            ++s.sub;
        } else {
            s.sub = s.savedQuizSub < 3 ? 1 : 3;
            s.inExtraPractice = 0;
        }
        return;
    }
    if (s.remedialStage == 0)
        s.savedQuizSub = s.sub;
    const bool pass = lv == 2 || s.proficiencyPending
        || (accuracy >= m_requirements.accuracy[size_t(lv)] && speed >= m_requirements.speed[size_t(lv)]);
    if (pass) {
        if (mode() == 1 || s.chapter % 3 != 0 || s.detourActive || s.proficiencyPending) {
            if (mode() == 1) {
                if (s.chapter == 4)
                    promotedIntermediate = true;
                if (s.chapter == 5)
                    promotedAdvanced = true;
                ++s.chapter;
            } else if (s.proficiencyPending) {
                s.proficiencyPending = 0;
                const int target = remedialChapter(lastAnalysis, mu().knownKeys, s.chapter);
                if (target < 1) {
                    if (s.chapter == 24)
                        promotedAdvanced = true;
                    ++s.chapter;
                } else {
                    startDetour(target);
                }
            } else if (s.detourActive) {
                s.chapter = quint16(s.returnChapter + 1);
                s.detourActive = 0;
            } else {
                if (s.chapter == 10)
                    promotedIntermediate = true;
                ++s.chapter;
            }
            s.sub = 0;
            s.failCount = 0;
            s.remedialStage = 0;
        } else {
            s.proficiencyPending = 1;
            s.sub = quint16(s.sub + 3);
        }
    } else {
        lastStepWasNotFailedQuiz = false;
        ++s.failCount;
        if (s.remedialStage == 3)
            s.remedialStage = 0;
        if (s.failCount < 6) {
            if (s.remedialStage < 2) {
                s.inExtraPractice = 1;
                ++s.remedialStage;
                s.sub = quint16(s.sub + (s.remedialStage == 1 ? 1 : 2));
            } else {
                s.sub = 0;
                s.remedialStage = 3;
            }
        } else {
            s.sub = 0;
            s.remedialStage = 0;
            s.failCount = 0;
            tooManyFailures = true;
        }
    }
}

void Course::previousLesson()
{
    ModeScript &s = script();
    if (s.proficiencyPending) {
        s.sub = quint16(qMax(0, int(s.sub) - 2));
        s.proficiencyPending = 0;
    }
    s.sub = quint16(qMax(0, int(s.sub) - 1));
    for (;;) {
        const CurriculumRecord &r = m_curriculum.record(mode(), s.chapter, s.sub);
        if (!r.valid || s.sub == 0)
            break;
        const QString type = r.lessonType;
        if (type == QLatin1String("LL_DRILL") || type == QLatin1String("LL_PROF"))
            s.sub = quint16(s.sub - 1);
        else
            break;
    }
}

void Course::chooseAdvancedSub()
{
    ModeScript &s = script();
    if (level() != 2 || s.sub == 0)
        return;
    const int freq = m_user.settings.gameFrequency;
    bool game = false;
    if (freq == 1)
        game = m_rng.range(1, 4) == 1;
    else if (freq == 2)
        game = m_rng.range(1, 2) == 1;
    if (mode() == 1)
        s.sub = quint16(game ? m_rng.range(11, 19) : m_rng.range(1, 10));
    else
        s.sub = quint16(game ? m_rng.range(29, 41) : m_rng.range(1, 28));
}

void Course::applyPlacement(int resultIndex)
{
    struct Row {
        int chapter;
        char through;
        int goal;
        int level;
    };
    static const Row typing[8] = {{1, 'f', 20, 0},  {3, 'i', 20, 0},  {7, 'p', 20, 0}, {10, ',', 20, 0},
                                  {11, 'Y', 30, 1}, {13, '!', 30, 1}, {14, '3', 30, 1}, {25, '/', 40, 2}};
    static const Row tenKey[8] = {{1, '6', 100, 0}, {2, '9', 100, 0}, {3, '3', 20, 0},  {5, '.', 150, 1},
                                  {6, '.', 200, 2}, {6, '.', 200, 2}, {6, '.', 200, 2}, {6, '.', 200, 2}};
    const int index = std::clamp(resultIndex, 0, 7);
    const Row r = mode() ? tenKey[index] : typing[index];
    ModeScript &s = script();
    s.chapter = quint16(r.chapter);
    s.sub = 0;
    setLevel(r.level);
    markKeysKnownThrough(QLatin1Char(r.through));
    mu().lessonGoal = quint16(qMax(r.goal, requiredSpeed()));
}

int Course::goalAssessmentId()
{
    if (level() != 2)
        return 0;
    if (--m_goalCounter < 0) {
        m_goalCounter = 4;
        return mode() ? m_rng.range(8700, 8702) : m_rng.range(8600, 8602);
    }
    return 0;
}

} // namespace qe
