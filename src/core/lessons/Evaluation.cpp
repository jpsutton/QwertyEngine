// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/Evaluation.h"

#include "lessons/CFormat.h"
#include "lessons/Scoring.h"
#include "session/Session.h"

#include <QDateTime>

namespace qe {

namespace {

void addToRecent(Session &session, const LessonItem &item, int copies)
{
    if (item.isReplay() || item.windowType == 11 || item.option(15))
        return;
    // The entry is a fresh object (spec 04 §16.1 "Recent-list entries"): tag and field 18 take the object's
    // defaults, the content source is the curriculum marker, the time limit 2048 / 0 by window type.
    LessonRecord entry = item.rec;
    entry.tag = "Mavis100";
    entry.trailer = 46;
    entry.timeLimit = item.windowType >= 3 ? 2048 : 0;
    entry.sourceId = item.recentSource;
    // The single-line game typing window clears L6 on the item when it is set up (Check-Out Time excepted).
    if (item.gameLesson >= 4 && item.gameLesson != 8 && item.gameLesson != 11)
        entry.optionFlags[6] = 0;
    QList<LessonRecord> &recent = session.user().recent;
    for (int i = 0; i < copies; ++i)
        recent.prepend(entry);
    while (recent.size() > 10)
        recent.removeLast();
}

Triple operator+(const Triple &a, const Triple &b)
{
    return {a.errors + b.errors, a.elapsedMs + b.elapsedMs, a.keystrokes + b.keystrokes};
}

void record(Session &session, int mode, int kind, const Triple &t, const LessonItem &item, const CurriculumRecord &courseLesson)
{
    ModeStats &s = session.user().stats.mode[size_t(mode)];
    s.totalTypingMs += t.elapsedMs;
    if (kind != 2) {
        s.last = t;
        s.recent.append(t);
        while (s.recent.size() > 5)
            s.recent.removeFirst();
        Triple sum;
        for (const Triple &r : std::as_const(s.recent))
            sum = sum + r;
        s.recentSum = sum;
    }
    if (kind > 0) {
        HistoryRecord h;
        h.result = t;
        h.time = quint32(QDateTime::currentSecsSinceEpoch());
        h.kind = quint32(kind);
        h.goalAtTime = session.user().user.mode[size_t(mode)].userGoal;
        h.title = courseLesson.valid ? courseLesson.title : item.rec.title;
        h.keys = courseLesson.valid ? courseLesson.keys : QString();
        s.history.append(h);
        while (s.history.size() > 75)
            s.history.removeFirst();
    }
}

QString promptText(Session &session, int id)
{
    return session.install().str(id);
}

} // namespace

QString feedbackText(Session &session, const LessonItem &item, const Evaluation &e, int errors)
{
    const QStringList l9008 = splitList(session.lessonObject(9008));
    auto entry = [&](int i) { return i >= 0 && i < l9008.size() ? l9008[i] : QString(); };
    const int mode = item.rec.mode;
    QString opener;
    Rand &rng = session.rng();
    // After a failed quiz the text is built with rating 0; the spoken reaction keeps the real one
    // (spec 04 §9.3).
    const int textRating = session.course().lastStepWasNotFailedQuiz ? e.rating : 0;
    switch (textRating) {
    case 0: opener = entry(rng.range(14, 19)); break;
    case 1: opener = entry(rng.range(20, 25)); break;
    case 2: opener = entry(rng.range(26, 27)); break;
    default: opener = entry(rng.range(28, 31)); break;
    }
    // The proficiency opener is used while the flag is set at the time the text is built, that is
    // on the quiz that has just sent the user to the proficiency lesson.
    if (session.course().script().proficiencyPending)
        opener = textRating == 2 ? session.install().exeText("Good job.", QStringLiteral("Good job."))
                               : session.install().exeText("Don't get discouraged.", QStringLiteral("Don't get discouraged."));
    const QString unit = entry(mode == 1 ? 35 : 34).mid(1); // the unit with its extra first letter dropped
    const QString label = entry(mode == 1 ? 32 : 33);
    QString text = opener;
    text += formatC(entry(1), {e.accuracyPct});
    text += formatC(entry(2), {label, e.grossSpeed, unit});
    text += formatC(errors == 1 ? entry(3) : entry(4), {errors});
    text += formatC(entry(5), {e.adjustedSpeed, entry(mode == 1 ? 35 : 34)}); // the only place for the 4-letter unit
    return text;
}

Evaluation evaluateLesson(Session &session, LessonItem &item, const LessonResult &r)
{
    Evaluation e;
    Course &course = session.course();
    const int mode = item.rec.mode;
    const bool courseMode = r.appMode == 0;
    // A game item: Game Hall items carry the builder kind id - 3 as their window type (spec 04 §16.4),
    // so the game id decides, not the window type.
    const bool game = item.gameLesson >= 4 && item.gameLesson != 11;
    const bool quit = r.end == LessonResult::End::Quit;

    e.accuracyPct = accuracyPercent(r.keystrokes, r.errors);
    e.accuracyTrunc = accuracyTruncated(r.keystrokes, r.errors);
    e.grossSpeed = int(typingSpeed(mode, r.chars, r.elapsedMs));
    e.adjustedSpeed = int(adjustedSpeed(quint32(e.grossSpeed), accuracyFraction(r.keystrokes, r.errors)));

    // Outcome codes (spec 04 §9.2).
    if (quit)
        e.outcome = 2;
    else if (r.end == LessonResult::End::TimeExpired)
        e.outcome = 3;
    else if (r.end == LessonResult::End::TooManyErrors)
        e.outcome = 4;
    else if (game || !courseMode)
        e.outcome = 5;
    else
        e.outcome = 6;

    const bool placementEnd = r.placement;
    ModeUser &mu = session.user().user.mode[size_t(mode)];
    const CurriculumRecord courseLesson = course.current();

    // The recent-lesson list: at every lesson end, twice for time expired / too many errors.
    // INTRO and DRILL lessons that end normally never reach this step in the original (spec 04 §9.2).
    if (!((item.windowType == 0 || item.windowType == 1) && e.outcome >= 5) && !placementEnd)
        addToRecent(session, item, (e.outcome == 3 || e.outcome == 4) ? 2 : 1);

    // Any lesson end on the lesson screen in course mode clears the placement flag.
    // The placement test's own end keeps the flag until its record has been saved (spec 04 §7.1).
    if (courseMode && !game && !placementEnd)
        course.setPlacementPending(false);

    if (quit)
        return e;
    // A course game ended by time / too many errors still advances the course for Chameleon Picnic (window type 4,
    // any ending) and Flying Machine (type 5, F19/F20 clear); other games do not (spec 04 §9.2).
    const bool failedAdvance = (e.outcome == 3 || e.outcome == 4) && courseMode && item.fromCourse && !item.isCustom() && !item.isReplay()
        && (item.windowType == 4 || (item.windowType == 5 && !item.flag(19) && !item.flag(20)));
    auto advanceAfterFailedGame = [&]() {
        if (failedAdvance)
            course.afterLesson(item.def, e.accuracyTrunc, e.grossSpeed, session.keyStats(mode).last);
    };
    if (e.outcome == 3) {
        mu.lessonGoal = quint16(qMax(int(mu.lessonGoal * 0.9), course.requiredSpeed()));
        e.text = promptText(session, 7300);
        advanceAfterFailedGame();
        return e;
    }
    if (e.outcome == 4) {
        e.text = promptText(session, 7303);
        advanceAfterFailedGame();
        return e;
    }
    if (placementEnd) {
        // The placement test reaches the key analysis too, with its typed string cut back to its leading part
        // (spec 04 §10.3); the result itself is handled by the lesson screen.
        KeystrokeLog log;
        log.expected = item.rec.text.left(int(r.typed.size()));
        log.typed = r.typed;
        log.intervals = r.intervals;
        log.stopOnError = item.flag(0);
        const KeyMap::Kind kb = session.user().user.keyboardStyle ? KeyMap::Natural : KeyMap::Standard;
        session.keyStats(mode).add(analyzeKeys(log, mode, kb));
        return e;
    }

    const bool intro = item.windowType == 0 && !game;
    const bool drill = item.windowType == 1 && !game;
    const Triple t{r.errors, r.elapsedMs, r.keystrokes};

    const bool plainCourseItem = item.fromCourse && !item.isCustom() && !item.isReplay() && courseMode;
    if (intro) {
        // A completed INTRO moves on to the next lesson (spec 04 §8.2).
        if (plainCourseItem)
            course.afterLesson(item.def, 0, 0, {});
        return e;
    }
    if (drill) {
        // DRILL time is not added to the total typing time (round 9b TT-D).
        if (plainCourseItem)
            course.afterLesson(item.def, 0, 0, {});
        return e;
    }

    // Key analysis runs only for outcome 6 (a lesson finished on the lesson screen in course mode) and for a
    // finished speed test; never for games, designer tests, Practice or aborted/failed runs (spec 04 §10.3).
    if (e.outcome == 6 || (item.windowType == 11 && r.end == LessonResult::End::Completed)) {
        KeystrokeLog log;
        log.expected = item.rec.text;
        log.typed = r.typed;
        log.intervals = r.intervals;
        log.stopOnError = item.flag(0);
        const KeyMap::Kind kb = session.user().user.keyboardStyle ? KeyMap::Natural : KeyMap::Standard;
        session.keyStats(mode).add(analyzeKeys(log, mode, kb));
    }

    const bool isCourseItem = item.fromCourse && !item.isCustom() && !item.isReplay();
    // Recording (spec 05 §7.1).
    if (game && !(courseLesson.valid && courseLesson.quizNumber > 0 && !item.flag(19) && !item.flag(20))) {
        session.user().stats.mode[size_t(mode)].totalTypingMs += r.elapsedMs;
    } else {
        const bool q = courseLesson.valid && courseLesson.quizNumber > 0 && !item.flag(19) && !item.flag(20);
        int kind = 0;
        if (q) {
            kind = 3;
            if (course.script().detourActive)
                kind = 1;
            if (course.script().proficiencyPending)
                kind = 4;
            if (course.level() == 2)
                kind = 5;
        }
        if (item.windowType == 11)
            kind = 2;
        record(session, mode, kind, t, item, courseLesson);
    }

    e.rating = feedbackRating(course.level(), mu.accuracyGoal ? mu.accuracyGoal : 90, e.accuracyPct, mu.lessonGoal, e.grossSpeed);

    // Adaptive goal and progression only for plain course lessons.
    if (isCourseItem && item.windowType >= 2 && courseMode) {
        const ModeStats &s = session.user().stats.mode[size_t(mode)];
        const quint32 recentSpeed = typingSpeed(mode, s.recentSum.keystrokes, s.recentSum.elapsedMs);
        const int R = int(adjustedSpeed(recentSpeed, accuracyFraction(s.recentSum.keystrokes, s.recentSum.errors)));
        mu.lessonGoal = quint16(adaptLessonGoal(mu.lessonGoal, R, course.level(), mode, course.requiredSpeed()));
        const QVector<quint16> last = session.keyStats(mode).last;
        const bool wasProficiency = course.script().proficiencyPending;
        course.afterLesson(item.def, e.accuracyTrunc, e.grossSpeed, last);
        e.tooManyFailures = course.tooManyFailures;
        (void)wasProficiency;
    }

    // Text and voice.
    e.text = feedbackText(session, item, e, int(r.errors));
    // Strings 6270/6271 are overwritten by the feedback text and never shown (spec 04 §8.2).
    e.promoted = course.promotedIntermediate || course.promotedAdvanced;
    if (course.script().detourActive)
        e.text = session.install().exeText("Results indicate that you have", QString()) + e.text;

    Rand &rng = session.rng();
    if (course.promotedIntermediate)
        e.voiceId = 3578 + rng.range(0, 2);
    else if (course.promotedAdvanced)
        e.voiceId = 3581 + rng.range(0, 1);
    else if (course.script().detourActive && course.script().sub == 0)
        e.voiceId = e.rating >= 2 ? 3587 + rng.range(0, 5) : 3583 + rng.range(0, 3);
    else if (e.rating == 2)
        e.voiceId = 3357 + rng.range(0, 10);
    else if (e.rating == 3)
        e.voiceId = 3389 + rng.range(0, 11);
    else
        e.voiceId = 3340 + rng.range(0, 9);
    course.promotedIntermediate = false;
    course.promotedAdvanced = false;

    // Goal achieved (spec 04 §9.5): only after a Goal Assessment, on the lesson screen.
    if (item.goalCheck && courseMode && e.adjustedSpeed >= mu.userGoal) {
        QString msg = fromWindows1252(session.lessonObject(mode == 1 ? 9272 : 9271));
        msg.replace(QStringLiteral("<name>"), session.user().user.firstName)
            .replace(QStringLiteral("<awpm>"), QString::number(e.adjustedSpeed))
            .replace(QStringLiteral("<goal>"), QString::number(mu.userGoal))
            .replace(QStringLiteral("<wpm>"), QString::number(e.grossSpeed))
            .replace(QStringLiteral("<acc>"), QString::number(e.accuracyPct));
        e.text = msg;
        e.goalAchieved = true;
        e.voiceId = 3710 + rng.range(0, 2);
    }
    return e;
}

} // namespace qe
