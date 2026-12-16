// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "lessons/TextGen.h"
#include "users/UserRecord.h"
#include "lessons/Curriculum.h"

namespace qe {

class Session;

// The runtime item everything typed is played from (spec 04 §16.1): the stored
// custom-lesson record plus what the engine derives for it.
struct LessonItem {
    LessonRecord rec;
    CurriculumRecord def;         // the curriculum record it came from (valid for course items)
    bool fromCourse = false;
    int windowType = 3;           // 0 intro .. 3 laptop, 4+ games, 11 speed test
    QString voiceCode;
    QString source;               // content keyword or literal text
    bool textIsSource = false;
    int length = 0;               // requested length for generated text
    bool goalCheck = false;
    bool hiddenText = false;
    QList<DictationCue> cues;
    QList<int> checkpoints;
    int dictationLetter = 0;
    int exercise = 0;
    int gameLesson = 0;           // window type >= 4 launches a game
    quint16 recentSource = 0x1026; // content source stored in the recent-list entry (spec 04 §16.1): 0x1027/0x1028 after INTRO/DRILL auto-advance

    bool flag(int i) const { return rec.definitionFlags[size_t(i)] != 0; }
    void setFlag(int i, bool v) { rec.definitionFlags[size_t(i)] = v ? 1 : 0; }
    bool option(int i) const { return rec.optionFlags[size_t(i)] != 0; }
    void setOption(int i, bool v) { rec.optionFlags[size_t(i)] = v ? 1 : 0; }
    bool isCustom() const { return flag(19); }
    bool isReplay() const { return flag(20); }
};

namespace itembuilder {

// Definition stage for a curriculum lesson (spec 04 §16.1, §2.1).
LessonItem course(Session &session, const CurriculumRecord &record);
// Generate the text (stage 2).
void generateText(Session &session, LessonItem &item);
// A stored custom lesson / history entry, ready to play.
LessonItem custom(Session &session, const LessonRecord &record, bool replay);
// A Game Hall item (spec 04 §16.4): `game` is the game's id 4..13.
LessonItem gameHall(Session &session, int game);
// Practice text and speed-test text (spec 04 §13).
LessonItem practice(Session &session, const QString &text);
LessonItem speedTest(Session &session, const QString &text, const QString &title);

// Option flags L0..L15 from the user's S flags and the item's defaults (spec 04 §16.3).
void combineOptions(const Session &session, LessonItem &item, int tIntro, int tTimer, int tCaret);

// The time limit in seconds the item runs with, 0 for none (spec 04 §6.6).
int timeLimitSeconds(const Session &session, const LessonItem &item);

} // namespace itembuilder

} // namespace qe
