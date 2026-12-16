// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/ItemBuilder.h"

#include "lessons/Scoring.h"
#include "session/Session.h"

namespace qe {
namespace itembuilder {

namespace {

void applyTextRequest(Session &session, const LessonItem &item, TextRequest &req)
{
    const int mode = session.mode();
    req.mode = item.rec.mode;
    req.ageGroup = session.user().user.ageGroup;
    req.level = session.course().level();
    req.chapter = item.fromCourse ? int(item.def.chapter) % 100 : session.course().script().chapter;
    req.spacingTwo = session.spacingTwo();
    req.knownCount = session.user().user.mode[size_t(item.rec.mode)].knownKeys;
    req.f19 = item.flag(19);
    req.f23 = item.flag(23);
    req.normalFlag = item.fromCourse ? item.def.normalFlag : true;
    req.columnLayout = item.flag(18);
    req.keys = item.fromCourse ? item.def.keys : QString();
    req.length = item.length;
    req.textIsSource = item.textIsSource;
    req.source = item.source;
    const KeyStats &ks = session.keyStats(mode);
    req.weakLetters = weakestLetters(ks.last, ks.persistent);
}

} // namespace

void combineOptions(const Session &session, LessonItem &item, int tIntro, int tTimer, int tCaret)
{
    const SettingsInfo &s = session.user().settings;
    auto &L = item.rec.optionFlags;
    const quint16 *S = s.s.data();
    L[0] = S[0] | 0;
    L[1] = S[1] | 0;
    L[2] = 0;
    L[3] = 0;                                  // AND with a default of 0
    L[4] = quint16(S[4] & tTimer);
    L[5] = S[5];
    L[6] = quint16(S[6] | tCaret);
    L[7] = S[7];
    L[8] = S[8];
    L[9] = quint16(S[9] | tIntro);
    L[10] = S[10];
    L[11] = 0;
    L[12] = S[12];
    L[13] = S[13];
    L[14] = 0;
    L[15] = 0;
}

LessonItem course(Session &session, const CurriculumRecord &record)
{
    LessonItem item;
    Course &c = session.course();
    const UserRecord &u = session.user();
    const int mode = session.mode();
    CurriculumRecord r = record;
    QString voice = r.voiceCode;
    QString intro = r.mavisIntro;
    int windowType = r.windowType();
    const int freq = u.settings.gameFrequency;

    // Games frequency adjustments (spec 04 §2.1 step 2), evaluated on the raw voice code.
    if (freq == 0 && voice == QLatin1String("GDW")) {
        windowType = 3;
        voice = QStringLiteral("COW");
        intro = session.install().exeText("You're doing very well so far!", intro);
    } else if (freq == 2 && (voice == QLatin1String("GDW2") || voice == QLatin1String("REM2"))) {
        const bool wasRem = voice == QLatin1String("REM2");
        intro = session.install().exeText(wasRem ? "How about a game while" : "You're doing great so far!", intro);
        voice = wasRem ? QStringLiteral("REM") : QStringLiteral("GDW");
        if (mode == 1)
            windowType = r.tier == 0 ? 6 : 8;
        else if (wasRem)
            windowType = r.chapter < 13 ? 5 : 7;
        else
            windowType = session.rng().range(0, 1) ? 7 : 6;
    }
    if (voice == QLatin1String("GDW2"))
        voice = QStringLiteral("COW");
    if (voice == QLatin1String("REM2"))
        voice = QStringLiteral("REM");
    // During a remedial detour the intro of chapter 10 subs 5 and 6 is replaced.
    if (c.script().detourActive && r.chapter == 10) {
        if (r.sub == 5)
            intro = session.install().exeText("More practice using the keys", intro);
        else if (r.sub == 6)
            intro = session.install().exeText("It's time for another quiz!", intro);
    }

    item.def = r;
    item.fromCourse = true;
    item.windowType = windowType;
    item.gameLesson = windowType >= 4 ? windowType : 0;
    item.voiceCode = voice;
    item.rec.title = r.title;
    item.rec.description = intro;
    item.rec.lessonType = quint16(windowType);
    item.rec.mode = quint16(mode);
    item.rec.timeLimit = 0;
    item.rec.maxErrors = 231;
    item.rec.targetSpeed = c.mu().lessonGoal;
    item.rec.accuracyGoal = c.mu().accuracyGoal ? c.mu().accuracyGoal : 90;
    item.rec.sourceId = 0x8000;
    item.source = r.text;
    item.textIsSource = r.textIsSource;
    item.length = int(r.length);
    item.goalCheck = r.normalFlag && r.quizNumber >= 1;

    // Definition flags (spec 04 §16.2).
    const bool intro0 = windowType == 0;
    item.setFlag(0, intro0 || windowType == 4);
    if (windowType >= 1 && windowType <= 3)
        item.setFlag(0, false);
    if (item.rec.accuracyGoal >= 100)
        item.setFlag(0, true);
    item.setFlag(14, true);
    if (mode == 1 && windowType == 3 && c.level() > 0)
        item.setFlag(18, true);
    if (r.text.startsWith(QLatin1String("TRANSCRIPTION")))
        item.setFlag(5, true);
    if (r.text.startsWith(QLatin1String("DICTATION")))
        item.setFlag(6, true);

    // Option defaults: timer off for beginner course lessons, caret hidden and Backspace
    // off in intros, caret hidden in games.
    const int tTimer = c.level() == 0 ? 0 : 1;
    combineOptions(session, item, intro0 ? 1 : 0, tTimer, (intro0 || windowType >= 4) ? 1 : 0);
    return item;
}

void generateText(Session &session, LessonItem &item)
{
    TextRequest req;
    applyTextRequest(session, item, req);
    TextGenerator gen([&](int id) { return session.lessonObject(id); }, session.rng());
    GeneratedText g;
    if (!item.textIsSource && item.rec.sourceId != 0x8000 && item.source.isEmpty()) {
        // A stored item with a content code: the text is already in the record.
        g = TextGenerator::postProcess(item.rec.text, req.spacingTwo, false);
    } else {
        g = gen.generate(req);
    }
    item.rec.text = g.text;
    item.hiddenText = g.hidden || item.flag(5) || item.flag(6);
    item.cues = g.cues;
    item.checkpoints = g.checkpoints;
    item.exercise = g.exercise;
    item.dictationLetter = g.dictationLetter;
    if (g.hidden && g.dictationLetter > 0)
        item.setFlag(6, true);
    if (g.hidden && g.exercise > 0)
        item.setFlag(5, true);
    // Each generation moves the difficulty-drift counter (spec 04 §16.1).
    if (session.user().script.gameDrift > -32000 && session.user().script.gameDrift < 32000)
        session.user().script.gameDrift = qint16(session.user().script.gameDrift + (item.windowType < 4 ? -1 : 1));
}

LessonItem custom(Session &session, const LessonRecord &record, bool replay)
{
    LessonItem item;
    item.rec = record;
    item.windowType = record.lessonType;
    item.gameLesson = item.windowType >= 4 && item.windowType != 11 ? item.windowType : 0;
    item.textIsSource = false;
    item.source = record.text;
    item.setFlag(19, true);
    item.setFlag(20, replay);
    if (record.definitionFlags[5])
        item.hiddenText = true;
    if (record.definitionFlags[6])
        item.hiddenText = true;
    item.rec.mode = record.mode;
    const int tIntro = item.windowType == 0 ? 1 : 0;
    combineOptions(session, item, tIntro, 1, item.windowType >= 4 ? 1 : 0);
    // A replayed item keeps its stored L15; a custom lesson started from the designer is always L15 = 1 (so it
    // never reaches the recent list, spec 05 §6.2).
    item.rec.optionFlags[15] = replay ? record.optionFlags[15] : 1;
    // A stored item keeps its text; a dictation item keeps its cue map: `d` and two digits
    // mark where clip n starts (spec 05 §6.2).
    item.cues.clear();
    const QString &map = record.cueMap;
    for (int i = 0; i + 2 < map.size(); ++i) {
        if (map[i] == QLatin1Char('d') && map[i + 1].isDigit() && map[i + 2].isDigit()) {
            const int n = map.mid(i + 1, 2).toInt();
            if (n >= 1 && n <= record.dictationClips.size()) {
                DictationCue c;
                c.position = i;
                c.name = record.dictationClips[n - 1];
                item.cues.append(c);
            }
            i += 2;
        }
    }
    return item;
}

LessonItem gameHall(Session &session, int game)
{
    LessonItem item;
    const int mode = session.mode();
    const Course &c = session.course();
    const int goal = qMax(int(c.mu().lessonGoal), 20);
    int words = 30 + (c.level() == 2 ? 10 : 0);
    if (mode == 1)
        words *= 3;
    const int length = mode == 1 ? words : words * 5;
    item.length = length;
    item.textIsSource = true;
    item.windowType = game - 3;
    item.gameLesson = game;
    switch (game) {
    case 4: item.source = QStringLiteral("COMMON_WORDS"); break;
    case 5: item.source = QStringLiteral("500_WORDS"); break;
    case 6: item.source = QStringLiteral("500_WORDS"); break;
    case 9: item.source = QStringLiteral("PATTERN_WORDS"); break;
    default: item.source = QStringLiteral("COMMON_WORDS"); break;
    }
    item.rec.title = QStringLiteral("Game");
    item.rec.mode = quint16(mode);
    item.rec.accuracyGoal = 90;
    item.rec.maxErrors = quint16(qMin(255, length / 2));
    item.rec.targetSpeed = quint16(goal);
    item.rec.lessonType = quint16(game);
    item.setFlag(19, true);
    item.setFlag(23, true);
    if (game == 9)
        item.setFlag(3, true);
    combineOptions(session, item, 0, 1, 1);
    item.rec.optionFlags[15] = 1;
    item.rec.timeLimit = quint16(gameTimeLimit(length, mode, goal));
    return item;
}

LessonItem practice(Session &session, const QString &text)
{
    LessonItem item;
    item.rec.text = text;
    item.rec.mode = quint16(session.mode());
    item.rec.title = QStringLiteral("Practice");
    item.windowType = 3;
    item.rec.maxErrors = 255;
    item.rec.accuracyGoal = 90;
    item.setFlag(19, true);
    combineOptions(session, item, 0, 1, 0);
    item.rec.optionFlags[15] = 1;
    return item;
}

LessonItem speedTest(Session &session, const QString &text, const QString &title)
{
    LessonItem item = practice(session, text);
    item.rec.title = title;
    item.windowType = 11;
    item.rec.lessonType = 11;
    item.rec.mode = 0; // speed tests are built in Typing mode
    return item;
}

int timeLimitSeconds(const Session &session, const LessonItem &item)
{
    const bool timerOn = session.user().settings.s[4] != 0;
    if (item.windowType == 11)
        return 0;
    if (item.fromCourse && !item.isCustom()) {
        if (!timerOn || item.windowType < 2 || session.user().user.mode[size_t(item.rec.mode)].level == 0)
            return 0;
        return curriculumTimeLimit(int(item.rec.text.size()), item.rec.mode, item.rec.targetSpeed);
    }
    if (item.rec.timeLimit > 0)
        return item.rec.timeLimit;
    if (timerOn && item.windowType > 1)
        return 3599;
    return 0;
}

} // namespace itembuilder
} // namespace qe
