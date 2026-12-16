// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "lessons/Course.h"
#include "lessons/KeyAnalysis.h"
#include "lessons/Scoring.h"
#include "lessons/TextGen.h"

#include <QTest>

using namespace qe;
using namespace testutil;

namespace {

void putStr(QByteArray &b, const QString &s)
{
    const QByteArray l = s.toLatin1();
    put32(b, quint32(l.size()));
    b.append(l);
}

QByteArray record(int chapter, int sub, const QString &type, bool quiz, int quizNumber, const QString &keys, bool normal, int tier,
                  const QString &voice, const QString &text = QStringLiteral("COMMON_WORDS"))
{
    QByteArray b;
    put32(b, quint32(chapter));
    put32(b, quint32(sub));
    putStr(b, QStringLiteral("Lesson %1.%2").arg(chapter).arg(sub));
    putStr(b, QStringLiteral("intro"));
    putStr(b, text);
    put32(b, 1);
    put32(b, quiz ? 1 : 0);
    put32(b, quint32(quizNumber));
    put32(b, 0);
    put32(b, type == QLatin1String("LL_INTRO") ? 1 : 0);
    put32(b, 150);
    putStr(b, type);
    putStr(b, keys);
    put32(b, normal ? 1 : 0);
    put32(b, quint32(tier));
    putStr(b, voice);
    return b;
}

QByteArray list(const QStringList &entries)
{
    QByteArray b;
    for (const QString &e : entries) {
        b.append(e.toLatin1());
        b.append('\x07');
    }
    return b;
}

// Chapter 1 (base 6001): intro, drill, practice, quiz (sub 3), extra practice 1, 2.
// Chapter 3 (base 6015): ... quiz at 3, proficiency at 6.
QByteArray provide(int id)
{
    static const QStringList types = {"LL_INTRO", "LL_DRILL", "LL_LAPTOP", "LL_LAPTOP", "LL_LAPTOP", "LL_LAPTOP"};
    if (id >= 6001 && id <= 6006) {
        const int sub = id - 6001;
        return record(1, sub, types[sub], sub == 3, sub == 3 ? 1 : 0, QStringLiteral("asdf"), sub < 3, 0, QStringLiteral("KIW"));
    }
    if (id >= 6007 && id <= 6014)
        return record(2, id - 6007, QStringLiteral("LL_LAPTOP"), id == 6010, id == 6010 ? 2 : 0, QStringLiteral("jkl;"), true, 0, QStringLiteral("KPW"));
    if (id >= 6015 && id <= 6022) {
        const int sub = id - 6015;
        return record(3, sub, sub == 6 ? QStringLiteral("LL_PROF") : QStringLiteral("LL_LAPTOP"), sub == 3 || sub == 6, sub == 3 ? 3 : sub == 6 ? 4 : 0,
                      QStringLiteral("ei"), sub < 3, 0, QStringLiteral("KPW"));
    }
    if (id >= 6023 && id <= 6028)
        return record(4, id - 6023, QStringLiteral("LL_LAPTOP"), false, 0, QStringLiteral("gh'"), true, 0, QStringLiteral("KPW"));
    return QByteArray();
}

} // namespace

class TestLessons : public QObject
{
    Q_OBJECT

    Curriculum m_curriculum;
    UserRecord m_user;
    Rand m_rng{7};

    Course makeCourse()
    {
        m_user = UserRecord();
        Course c(m_curriculum, m_user, m_rng);
        LessonRequirements r;
        r.speed = {10, 20, 25};
        r.accuracy = {50, 60, 70};
        c.setRequirements(r);
        c.script().chapter = 1;
        c.setPlacementPending(false);
        return c;
    }

private slots:
    void initTestCase() { m_curriculum.load(provide); }

    void accuracyAndSpeedFormulas()
    {
        QCOMPARE(accuracyPercent(100, 3), 97);
        QCOMPARE(accuracyPercent(1000, 1), 99);    // 99.9 rounds to 100 but an error was made
        QCOMPARE(accuracyPercent(200, 199), 1);    // never 0 while something was right
        QCOMPARE(accuracyPercent(0, 0), 0);
        QCOMPARE(accuracyTruncated(1000, 1), 99);
        QCOMPARE(accuracyTruncated(3, 1), 66);
        QCOMPARE(int(typingSpeed(0, 250, 60000)), 50);   // 250 chars in a minute = 50 words
        QCOMPARE(int(typingSpeed(1, 250, 60000)), 250);  // ten-key counts keys
        QCOMPARE(int(typingSpeed(0, 10, 0)), 0);
        QCOMPARE(int(adjustedSpeed(50, 0.9)), 45);
    }

    void feedbackRatingFollowsTheAccuracyGoal()
    {
        QCOMPARE(feedbackRating(0, 90, 85, 20, 30), 2);
        QCOMPARE(feedbackRating(0, 90, 84, 20, 30), 0);
        QCOMPARE(feedbackRating(1, 90, 100, 20, 30), 2);
    }

    void adaptiveGoalMovesTenPercent()
    {
        QCOMPARE(adaptLessonGoal(20, 40, 0, 0, 10), 22);  // R > 1.1 G and R > F: G = max(trunc(G*1.1), F)
        QCOMPARE(adaptLessonGoal(40, 10, 0, 0, 10), 36);  // R < 0.9 G
        QCOMPARE(adaptLessonGoal(20, 20, 0, 0, 25), 25);  // never below the required speed
    }

    void timeLimits()
    {
        QCOMPARE(curriculumTimeLimit(250, 0, 20), int(250 / 5.0 / 20 * 1.7 * 60));
        QCOMPARE(placementIndex(2), 1);
        QCOMPARE(placementIndex(9), 7);
        QCOMPARE(placementIndex(1), 0);
    }

    void curriculumRecordsAreFoundByChapterAndSub()
    {
        QCOMPARE(m_curriculum.record(0, 1, 3).isQuiz, true);
        QCOMPARE(m_curriculum.record(0, 1, 0).isIntro, true);
        QCOMPARE(m_curriculum.record(0, 1, 0).windowType(), 0);
        QCOMPARE(m_curriculum.record(0, 3, 6).windowType(), 2);
        QCOMPARE(m_curriculum.lessonCount(0, 1), 6);
        QVERIFY(m_curriculum.record(0, 1, 9).chapter != 1u); // ids are contiguous: that is chapter 2
        QVERIFY(!m_curriculum.record(0, 25, 99).valid);
        QCOMPARE(Curriculum::baseId(1, 4), 8024);
    }

    void listsSplitOnBell()
    {
        QCOMPARE(splitList(QByteArray("one\x07two\x07three\x07\0", 14)), (QStringList{"one", "two", "three"}));
    }

    void aNonQuizAdvancesTheSub()
    {
        Course c = makeCourse();
        c.afterLesson(m_curriculum.record(0, 1, 0), 0, 0, {});
        QCOMPARE(c.script().sub, quint16(1));
    }

    void passingAQuizMovesToTheNextChapter()
    {
        Course c = makeCourse();
        c.script().sub = 3;
        c.afterLesson(m_curriculum.record(0, 1, 3), 80, 15, {});
        QCOMPARE(c.script().chapter, quint16(2));
        QCOMPARE(c.script().sub, quint16(0));
        QCOMPARE(c.script().failCount, quint16(0));
    }

    void failingAQuizGoesThroughExtraPractice()
    {
        Course c = makeCourse();
        c.script().sub = 3;
        c.afterLesson(m_curriculum.record(0, 1, 3), 10, 1, {});
        QCOMPARE(c.script().inExtraPractice, quint16(1));
        QCOMPARE(c.script().remedialStage, quint16(1));
        QCOMPARE(c.script().sub, quint16(4)); // Extra Practice 1
        QCOMPARE(c.script().savedQuizSub, quint16(3));
        c.afterLesson(m_curriculum.record(0, 1, 4), 90, 30, {}); // finishing it returns to the quiz
        QCOMPARE(c.script().sub, quint16(3));
        QCOMPARE(c.script().inExtraPractice, quint16(0));
        c.afterLesson(m_curriculum.record(0, 1, 3), 10, 1, {});
        QCOMPARE(c.script().remedialStage, quint16(2));
        QCOMPARE(c.script().sub, quint16(5)); // Extra Practice 2: sub += 2
        c.afterLesson(m_curriculum.record(0, 1, 5), 90, 30, {});
        c.afterLesson(m_curriculum.record(0, 1, 3), 10, 1, {});
        QCOMPARE(c.script().sub, quint16(0)); // restart the chapter from its intro
        QCOMPARE(c.script().remedialStage, quint16(3));
    }

    void sixFailuresAskTheStudent()
    {
        Course c = makeCourse();
        for (int i = 0; i < 6; ++i) {
            c.script().sub = 3;
            c.afterLesson(m_curriculum.record(0, 1, 3), 0, 0, {});
        }
        QVERIFY(c.tooManyFailures);
        QCOMPARE(c.script().failCount, quint16(0));
        QCOMPARE(c.script().sub, quint16(0));
    }

    void proficiencyLessonComesAfterEveryThirdChapter()
    {
        Course c = makeCourse();
        c.script().chapter = 3;
        c.script().sub = 3;
        c.afterLesson(m_curriculum.record(0, 3, 3), 90, 40, {});
        QCOMPARE(c.script().proficiencyPending, quint16(1));
        QCOMPARE(c.script().sub, quint16(6));
        c.afterLesson(m_curriculum.record(0, 3, 6), 90, 40, QVector<quint16>(kKeyBlockSize, 0));
        QCOMPARE(c.script().chapter, quint16(4));
        QCOMPARE(c.script().proficiencyPending, quint16(0));
        QCOMPARE(c.script().sub, quint16(0));
    }

    void aWeakKeyAfterTheProficiencyLessonStartsADetour()
    {
        Course c = makeCourse();
        c.script().chapter = 3;
        c.script().sub = 6;
        c.script().proficiencyPending = 1;
        c.mu().knownKeys = 10; // asdfjkl;ei
        QVector<quint16> analysis(kKeyBlockSize, 0);
        analysis[keyblock::LowerAccuracy + ('j' - 'a')] = 20; // j was introduced in chapter 2
        analysis[keyblock::LowerAccuracy + ('a' - 'a')] = 30; // a in chapter 1, but 20 is lower
        c.afterLesson(m_curriculum.record(0, 3, 6), 100, 100, analysis);
        QCOMPARE(c.script().detourActive, quint16(1));
        QCOMPARE(c.script().chapter, quint16(2));
        QCOMPARE(c.script().returnChapter, quint16(3));
        // Completing the detour chapter's quiz returns to returnChapter + 1.
        c.script().sub = 3;
        c.afterLesson(m_curriculum.record(0, 2, 3), 100, 100, {});
        QCOMPARE(c.script().chapter, quint16(4));
        QCOMPARE(c.script().detourActive, quint16(0));
    }

    void placementSetsChapterLevelAndKnownKeys()
    {
        Course c = makeCourse();
        c.applyPlacement(4);
        QCOMPARE(c.script().chapter, quint16(11));
        QCOMPARE(c.level(), 1);
        QVERIFY(c.knownKeys().contains(QLatin1Char('Y')));
        QCOMPARE(int(c.mu().lessonGoal), 30);
        c.applyPlacement(0);
        QCOMPARE(c.script().chapter, quint16(1));
        QCOMPARE(c.level(), 0);
        QCOMPARE(c.knownKeys(), QStringLiteral("asdf"));
    }

    void levelsResetTheKnownKeyCount()
    {
        Course c = makeCourse();
        c.setLevel(1);
        QCOMPARE(int(c.mu().knownKeys), 30);
        c.setLevel(2);
        QCOMPARE(int(c.mu().knownKeys), 59);
    }

    void startingALessonMarksItsKeysKnown()
    {
        Course c = makeCourse();
        c.enterLesson(m_curriculum.record(0, 1, 2));
        QCOMPARE(c.knownKeys(), QStringLiteral("asdf"));
        c.enterLesson(m_curriculum.record(0, 2, 0));
        QCOMPARE(c.knownKeys(), QStringLiteral("asdfjkl;"));
    }

    void previousSkipsBackOverDrillsToTheIntro()
    {
        Course c = makeCourse();
        c.script().sub = 2; // practice; the drill before it is skipped back to the intro
        c.previousLesson();
        QCOMPARE(c.script().sub, quint16(0));
    }

    void chapterZeroIsReadAsOneWithoutPendingPlacement()
    {
        Course c = makeCourse();
        c.script().chapter = 0;
        QCOMPARE(c.current().chapter, 1u);
        QCOMPARE(c.script().chapter, quint16(1));
    }

    void advancedLevelPicksARandomExercise()
    {
        Course c = makeCourse();
        c.setLevel(2);
        c.script().chapter = 25;
        c.script().sub = 1;
        c.mu().level = 2;
        for (int i = 0; i < 50; ++i) {
            c.script().sub = 1;
            c.chooseAdvancedSub();
            QVERIFY(c.script().sub >= 1 && c.script().sub <= 41);
        }
        m_user.settings.gameFrequency = 0; // never games
        for (int i = 0; i < 50; ++i) {
            c.script().sub = 1;
            c.chooseAdvancedSub();
            QVERIFY(c.script().sub <= 28);
        }
    }

    void requirementsComeFromTheIni()
    {
        IniFile ini;
        ini.parse(QStringLiteral("[Mavis Beacon 10]\nLessonReqAdult:TYPE=\"12 55 22 65 30 75\"\n"));
        const LessonRequirements r = LessonRequirements::fromIni(ini, 2, 0);
        QCOMPARE(r.speed[1], 22);
        QCOMPARE(r.accuracy[2], 75);
        const LessonRequirements d = LessonRequirements::fromIni(IniFile(), 2, 0);
        QCOMPARE(d.speed[0], 10);
        QCOMPARE(d.accuracy[0], 50);
    }

    void postProcessingHandlesEscapeCodes()
    {
        const QString esc(QChar(0x1F));
        const GeneratedText t = TextGenerator::postProcess(
            QStringLiteral("One.") + esc + "A" + QStringLiteral("Two") + esc + "@" + QStringLiteral("Three.") + esc + "A" + esc + "@"
                + QStringLiteral("Four ") + esc + "~" + QStringLiteral("five") + esc + QChar(0),
            true, false);
        QCOMPARE(t.text, QStringLiteral("One.  Two\rThree.\rFour five"));
        QCOMPARE(t.checkpoints, QList<int>{int(QStringLiteral("One.  Two\rThree.\rFour ").size())});
        const GeneratedText one = TextGenerator::postProcess(QStringLiteral("a.") + esc + "A" + QStringLiteral("b"), false, false);
        QCOMPARE(one.text, QStringLiteral("a. b"));
        const GeneratedText cues = TextGenerator::postProcess(QStringLiteral("x") + esc + "{DICT1.WA1}" + QStringLiteral("yy") + esc + "{DICT1.WA2}z", false, false);
        QCOMPARE(cues.text, QStringLiteral("xyyz"));
        QCOMPARE(cues.cues.size(), 2);
        QCOMPARE(cues.cues[1].position, 3);
        QCOMPARE(cues.cues[0].name, QStringLiteral("DICT1.WA1"));
        // 10-key column layout: every space run becomes one Enter.
        QCOMPARE(TextGenerator::postProcess(QStringLiteral("12  345 6"), false, true).text, QStringLiteral("12\r345\r6"));
    }

    void spacingTwoGrowsPeriodSpaces()
    {
        QCOMPARE(TextGenerator::postProcess(QStringLiteral("A. B.  C"), true, false).text, QStringLiteral("A.  B.  C"));
    }

    void numericTextUsesOnlyKnownKeysAndFillsTheLength()
    {
        Rand rng(3);
        TextGenerator gen([](int) { return QByteArray(); }, rng);
        TextRequest req;
        req.mode = 1;
        req.knownCount = 3; // 456
        req.length = 60;
        const QString t = gen.numeric(req, 60);
        QVERIFY(t.size() >= 55);
        for (const QChar c : t)
            QVERIFY(QStringLiteral("456 ").contains(c));
        // With 0 and . known, the "0.xx" groups appear.
        req.knownCount = 11;
        req.level = 1;
        const QString t2 = gen.numeric(req, 400);
        QVERIFY(t2.contains(QStringLiteral("0.")));
    }

    void randomWordsPickWholeEntries()
    {
        Rand rng(5);
        const QByteArray words = list({"alpha", "beta", "gamma"});
        TextGenerator gen([&](int) { return words; }, rng);
        const QString t = gen.randomWords(9019, 40);
        // Whole entries only; the text is not cut to the target (spec 04 §5.1): its length lies between
        // target - 1 and target + longest entry - 1.
        QVERIFY(t.size() >= 39 && t.size() <= 40 + 5 - 1);
        QVERIFY(!t.endsWith(QLatin1Char(' ')));
        for (const QString &w : t.split(QLatin1Char(' '), Qt::SkipEmptyParts))
            QVERIFY(w == QStringLiteral("alpha") || w == QStringLiteral("beta") || w == QStringLiteral("gamma"));
    }

    void dictionaryWordsAvoidUnknownKeys()
    {
        Rand rng(9);
        const QByteArray dict = list({"sad", "fad", "dad", "salad", "kale", "zebra", "quiz", "falls", "flask"});
        TextGenerator gen([&](int) { return dict; }, rng);
        TextRequest req;
        req.chapter = 1;
        req.knownCount = 4; // asdf
        req.ageGroup = 2;
        const QString t = gen.dictionary(req, 60);
        QVERIFY2(t.size() >= 59, qPrintable(QString::number(t.size()) + t)); // a trailing space is removed
        for (const QChar c : t)
            QVERIFY2(QStringLiteral("asdf ").contains(c), qPrintable(t));
    }

    void keyAnalysisFindsMistakes()
    {
        KeystrokeLog log;
        log.expected = QStringLiteral("asdf asdf");
        for (const QChar c : QStringLiteral("asxf asdf"))
            log.typed.append(c.unicode());
        log.intervals = QVector<int>(log.typed.size(), 200);
        const QVector<quint16> b = analyzeKeys(log, 0, KeyMap::Standard);
        QCOMPARE(int(b[keyblock::LowerAccuracy + ('a' - 'a')]), 100);
        QCOMPARE(int(b[keyblock::LowerAccuracy + ('d' - 'a')]), 50);   // one of two d's wrong
        QCOMPARE(int(b[keyblock::LowerAccuracy + ('s' - 'a')]), 100);
        QCOMPARE(int(b[keyblock::WrongRow + ('d' - 'a')]), 0);        // x is on the bottom row, same column? d: col 4, x: col 3
        QCOMPARE(int(b[keyblock::WrongColumn + ('d' - 'a')]), 0);
        QVERIFY(b[keyblock::LetterSpeed + 0] > 0);
        // keyAccuracy reads it back
        QCOMPARE(keyAccuracy(b, QLatin1Char('d'), 0), 50);
    }

    void transpositionsAreDetected()
    {
        KeystrokeLog log;
        log.expected = QStringLiteral("ab");
        for (const QChar c : QStringLiteral("ba"))
            log.typed.append(c.unicode());
        log.intervals = QVector<int>(2, 100);
        const QVector<quint16> b = analyzeKeys(log, 0, KeyMap::Standard);
        // Both keys count; each holds half of the transposition total.
        QCOMPARE(int(b[keyblock::Transposition + 0]), 50);
        QCOMPARE(int(b[keyblock::Transposition + 1]), 50);
    }

    void blocksMergeWithWeights()
    {
        QVector<quint16> a(kKeyBlockSize, 0), b(kKeyBlockSize, 0);
        a[0] = 80;
        b[0] = 40;
        a[1] = 50;
        b[2] = 30;
        const QVector<quint16> m = mergeBlocks(a, 3, b, 1);
        QCOMPARE(int(m[0]), (80 * 3 + 40) / 4);
        QCOMPARE(int(m[1]), 50);
        QCOMPARE(int(m[2]), 30);
        KeyStats stats;
        stats.add(a);
        QCOMPARE(int(stats.displayed()[0]), 80);
        QCOMPARE(stats.persistentCount, 1);
    }

    void weakestLettersAreRankedByFrequencyWeightedError()
    {
        QVector<quint16> last(kKeyBlockSize, 0), persistent(kKeyBlockSize, 0);
        // e (very frequent) at 50%, z (rare) at 0%: e wins.
        last[keyblock::LetterSpeed + 4] = 10;
        last[keyblock::LowerAccuracy + 4] = 50;
        last[keyblock::LetterSpeed + 25] = 10;
        last[keyblock::LowerAccuracy + 25] = 1;
        const QString weak = weakestLetters(last, persistent);
        QVERIFY(weak.startsWith(QLatin1Char('e')));
        QCOMPARE(weak.size(), 2);
        QCOMPARE(weakestLetters(QVector<quint16>(kKeyBlockSize, 0), QVector<quint16>(kKeyBlockSize, 0)), QString());
    }
};

QTEST_GUILESS_MAIN(TestLessons)
#include "tst_lessons.moc"
