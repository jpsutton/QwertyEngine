// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/LapTop.h"

#include "features/LessonDialogs.h"
#include "features/LessonRunner.h"
#include "features/Progress.h"
#include "lessons/CFormat.h"
#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QTimer>

namespace qe {

namespace {

// Mavis' spoken lesson intros by voice code (spec 04 §9.6).
int introVoice(const QString &code, Rand &rng)
{
    struct Pool {
        const char *code;
        int base;
        int count;
    };
    static const Pool pools[] = {{"REV", 3569, 3}, {"KIW", 3296, 3}, {"KPW", 3302, 3}, {"GDW", 3305, 3}, {"COW", 3308, 3},
                                 {"ERGW", 3311, 11}, {"QUW", 3322, 4}, {"KPEW", 3326, 3}, {"IDW", 3578, 2}, {"SPW", 3331, 3},
                                 {"NUW", 3334, 3}, {"ADV", 3337, 2}, {"RGW", 3389, 12}, {"DIW", 3350, 3}, {"ADW", 3353, 4},
                                 {"REM", 3563, 2}, {"PBW", 3565, 4}, {"SPDTST", 3594, 2}, {"GOALTST", 3322, 4}, {"EW", 3340, 10}};
    if (code == QLatin1String("PRW"))
        return rng.range(0, 1) ? 3746 : 3282;
    if (code == QLatin1String("KDW")) {
        static const int ids[6] = {3299, 3300, 3301, 3763, 3764, 3765};
        return ids[rng.range(0, 5)];
    }
    for (const Pool &p : pools) {
        if (code == QLatin1String(p.code))
            return p.base + rng.range(0, p.count - 1);
    }
    return 3311 + rng.range(0, 10);
}

class LapTopFeature : public Feature
{
public:
    explicit LapTopFeature(Shell &shell) : Feature(shell), m_session(*shell.session()), m_runner(shell, *shell.session(), this) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setBackground(11001);
        sh.setElement(QStringLiteral("IDC_PAUSE"), ButtonOp::Disable);
        sh.setElement(QStringLiteral("IDC_GOTO"), ButtonOp::Enable);
        drawKeyboard();
        createPanel();
        for (int id : {12149, 12150, 12172, 12173, 12174})
            sh.setControl(id, ButtonOp::Hide);
        m_runner.onEnd = [this](const LessonResult &r) { lessonEnded(r); };
        m_runner.onBeforeKey = [this](TypingSession &t) { return placementKey(t); };
        loadDefinition();
        // Start Lesson is focused on entering a normal course lesson, but not from the placement prompt
        // or the designer (round-7 LD9b).
        m_played = true; // Start is focused whichever way the screen was reached (spec 08 §5.2)
        showEntryPanel();
        updateButtons(true);
        entryVoice();
    }

    void shutdown() override
    {
        m_runner.clear();
        // Nothing of the lesson screen may stay on the stage (e.g. under the login screen).
        for (SpritePtr *sp : {&m_keyboard, &m_panelBoard, &m_panelText}) {
            if (*sp) {
                shell().stage().remove(*sp);
                sp->reset();
            }
        }
        m_tour.stop();
        if (m_session.loggedIn())
            m_session.save();
    }

    bool keyPress(QKeyEvent *e) override
    {
        if (m_state == State::Typing) {
            if (e->key() == Qt::Key_Escape) {
                pause();
                return true;
            }
            return m_runner.keyPress(e);
        }
        if (m_state == State::Idle && (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)) {
            if (shell().controlEnabled(12031) && shell().controlVisible(12031)) {
                startPressed();
                return true;
            }
        }
        return false;
    }

    bool mousePress(const QPoint &, Qt::MouseButton b) override
    {
        if (b == Qt::LeftButton)
            endTour();
        return false;
    }

    void pause() override
    {
        if (m_state != State::Typing)
            return;
        m_runner.pause(1146, 41216, [this](int id) {
            if (id == 1275)
                startOver();
            else if (id == 1146)
                finishNow(LessonResult::End::Quit);
        });
    }

    void applicationActivated(bool active) override
    {
        if (!active)
            endTour();
    }

    QString controlClicked(int id) override
    {
        endTour();
        switch (id) {
        case 12031:
            startPressed();
            break;
        case 1164:
            startOver();
            break;
        case 1165:
            skip();
            break;
        case 1019:
            previous();
            break;
        case 1178:
            if (m_state != State::Typing)
                openHistoryDialog(shell(), [this](const LessonRecord &r) { playChosen(r, true); });
            break;
        case 1020:
            if (m_state != State::Typing)
                openCustomDialog(shell(), false, [this](const LessonRecord &r) { playChosen(r, false); });
            break;
        case 1161:
            m_runner.replayCue(); // repeat audio: the current dictation clip
            break;
        default:
            break;
        }
        return QString();
    }

    void controlHover(int id) override
    {
        Shell &sh = shell();
        sh.setControl(12150, id == 1019 ? ButtonOp::Show : ButtonOp::Hide);
        sh.setControl(12149, id == 1165 ? ButtonOp::Show : ButtonOp::Hide);
    }

    int helpStringAt(const QPoint &p) override
    {
        const bool ten = m_session.mode() == 1;
        if (!ten) {
            if (QRect(QPoint(562, 161), QPoint(611, 190)).contains(p))
                return 63703;
            if (QRect(QPoint(562, 78), QPoint(611, 106)).contains(p))
                return 63704;
            if (QRect(QPoint(134, 313), QPoint(640, 480)).contains(p))
                return 63669;
            if (QRect(QPoint(31, 333), QPoint(80, 367)).contains(p))
                return 63406;
        } else {
            if (QRect(QPoint(1, 313), QPoint(410, 457)).contains(p))
                return 63669;
            if (QRect(QPoint(488, 329), QPoint(548, 367)).contains(p))
                return 63407;
        }
        return 63717;
    }

private:
    enum class State { Idle, Typing, Waiting };

    Course &course() { return m_session.course(); }
    bool hasNext() { return m_session.curriculum().record(m_session.mode(), course().script().chapter, course().script().sub + 1).chapter == m_item.def.chapter && m_session.curriculum().record(m_session.mode(), course().script().chapter, course().script().sub + 1).valid; }

    void drawKeyboard()
    {
        Shell &sh = shell();
        const int id = m_session.mode() == 1 ? 2491 : (m_session.user().user.keyboardStyle ? 2490 : 2489);
        const Bitmap bm = sh.assets().mavis(id);
        if (bm.isNull())
            return;
        m_keyboard = makeBitmapSprite(bm, sh.stage().palette());
        m_keyboard->pos = QPoint(0, 310);
        m_keyboard->z = 5;
        m_keyboard->passThrough = true;
        sh.stage().add(m_keyboard);
    }

    void createPanel()
    {
        Shell &sh = shell();
        const Bitmap bm = sh.assets().mavis(3154);
        if (!bm.isNull()) {
            m_panelBoard = makeBitmapSprite(bm, sh.stage().palette(), false);
            m_panelBoard->pos = QPoint(112, 27);
            m_panelBoard->z = 45;
            sh.stage().add(m_panelBoard);
        }
        m_panelText = std::make_shared<Sprite>();
        m_panelText->pos = QPoint(112 + 39, 27 + 20);
        m_panelText->z = 46;
        m_panelText->passThrough = true;
        sh.stage().add(m_panelText);
    }

    void showPanel(const QString &text)
    {
        if (m_panelBoard)
            m_panelBoard->visible = true;
        const QSize size(372 - 39, 113 - 20);
        m_panelText->image = renderText(text, size, Fonts::font(Fonts::Dialog), Qt::black,
                                        Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap);
        m_panelText->source = m_panelText->image.rect();
        m_panelText->visible = true;
        shell().stage().touch();
    }

    void hidePanel()
    {
        if (m_panelBoard)
            m_panelBoard->visible = false;
        m_panelText->visible = false;
        shell().stage().touch();
    }

    // A lesson picked from the history or the custom-lesson dialog starts at once.
    void playChosen(const LessonRecord &r, bool replay)
    {
        m_session.pendingLesson = r;
        m_session.pendingReplay = replay;
        loadDefinition();
        showEntryPanel();
        updateButtons(false);
        startPressed();
    }

    void loadDefinition()
    {
        if (m_session.pendingLesson) {
            m_item = itembuilder::custom(m_session, *m_session.pendingLesson, m_session.pendingReplay);
            m_placement = false;
            m_generated = true;
            m_completedThis = false;
            if (m_item.gameLesson < 4)
                m_session.pendingLesson.reset(); // games read it when they start
            for (int i = 0; i < 3; ++i)
                shell().setControl(12172 + i, i == course().level() ? ButtonOp::Show : ButtonOp::Hide);
            return;
        }
        Course &c = course();
        int ga = 0;
        if (shell().appMode() == 0 && !c.placementPending())
            ga = c.goalAssessmentId();
        const CurriculumRecord &rec = ga ? m_session.curriculum().byId(ga) : c.current();
        c.enterLesson(rec);
        m_item = itembuilder::course(m_session, rec);
        m_placement = c.placementPending() && rec.chapter == 0;
        m_generated = false;
        m_completedThis = false;
        // Level indicators: only the current level's is shown.
        for (int i = 0; i < 3; ++i)
            shell().setControl(12172 + i, i == c.level() ? ButtonOp::Show : ButtonOp::Hide);
    }

    QString descriptionText()
    {
        const Course &c = course();
        if (shell().appMode() == 0 && c.script().detourActive)
            return shell().str(6272);
        return m_item.rec.description;
    }

    void showEntryPanel()
    {
        m_showingResult = false;
        m_state = State::Idle;
        showPanel(descriptionText());
    }

    void entryVoice()
    {
        Shell &sh = shell();
        if (!sh.prefs().voice)
            return;
        if (m_placement) {
            sh.playVoiceId(m_session.rng().range(0, 1) ? 3746 : 3282);
            return;
        }
        if (!sh.onceKeySet(QStringLiteral("LessonIntro"))) {
            sh.setOnceKey(QStringLiteral("LessonIntro"));
            startTour(true);
        } else if (!sh.onceKeySet(QStringLiteral("LessonReentry"))) {
            sh.setOnceKey(QStringLiteral("LessonReentry"));
            startTour(false);
        } else {
            sh.playVoiceId(introVoice(m_item.voiceCode, m_session.rng()));
        }
    }

    // ---- tours (spec 08 §5.3)
    struct TourRow {
        int voice;
        int control;
        int ms;
    };

    void startTour(bool longTour)
    {
        m_tourRows.clear();
        m_tourRows.append({3766, 0, 1960});
        if (longTour) {
            m_tourRows.append({3767, 1020, 3885});
            m_tourRows.append({3769, 1161, 7250});
            m_tourRows.append({3771, 1178, 3987});
            m_tourRows.append({3772, 1019, 3676});
            m_tourRows.append({3772, 1165, 3976});
        }
        m_tourRows.append({3770, 12031, 5721});
        m_tourRow = 0;
        m_tourSaved.clear();
        for (const TourRow &r : std::as_const(m_tourRows))
            if (r.control)
                m_tourSaved[r.control] = shell().controlEnabled(r.control);
        m_tourStart = shell().now();
        shell().playVoiceId(m_tourRows[0].voice);
        connect(&m_tour, &QTimer::timeout, this, &LapTopFeature::tourTick, Qt::UniqueConnection);
        m_tour.start(200);
    }

    void tourTick()
    {
        Shell &sh = shell();
        if (!sh.prefs().voice) {
            endTour();
            return;
        }
        if (sh.now() - m_tourStart < m_tourRows[m_tourRow].ms)
            return;
        if (m_tourRows[m_tourRow].control)
            restoreTourControl(m_tourRows[m_tourRow].control);
        if (++m_tourRow >= m_tourRows.size()) {
            endTour();
            return;
        }
        m_tourStart = sh.now();
        const int prev = m_tourRows[m_tourRow - 1].voice;
        if (m_tourRows[m_tourRow].voice != prev)
            sh.playVoiceId(m_tourRows[m_tourRow].voice);
        if (m_tourRows[m_tourRow].control) {
            // Shown enabled and highlighted during its row, even when it is disabled otherwise.
            sh.setControl(m_tourRows[m_tourRow].control, ButtonOp::Enable);
            sh.setControl(m_tourRows[m_tourRow].control, ButtonOp::Highlight);
            sh.setControlFocus(m_tourRows[m_tourRow].control); // the row's control takes the focus from Start (LT1)
        }
    }

    void restoreTourControl(int id)
    {
        const bool was = m_tourSaved.value(id, true);
        shell().setControl(id, was ? ButtonOp::Enable : ButtonOp::Disable);
    }

    void endTour()
    {
        if (!m_tour.isActive())
            return;
        m_tour.stop();
        shell().fadeVoice(500);
        // An abort does not restore the control of the row that was running (original quirk,
        // spec 08 §5.3); a tour that ran to the end restored every row already.
        for (int i = 0; i < m_tourRows.size(); ++i) {
            if (m_tourRows[i].control && i != m_tourRow)
                restoreTourControl(m_tourRows[i].control);
        }
    }

    // ---- buttons (spec 08 §5.2)
    void updateButtons(bool firstDisplay)
    {
        Shell &sh = shell();
        const bool running = m_state == State::Typing;
        // History needs a recent lesson of the current typing mode (spec 08 §5.2).
        bool hasHistory = false;
        for (const LessonRecord &lr : m_session.user().recent)
            hasHistory |= int(lr.mode) == m_session.mode();
        const Course &c = course();
        const bool sub0 = c.script().sub == 0;
        const bool designer = sh.appMode() == 3;
        auto enable = [&](int id, bool on) { sh.setControl(id, on ? ButtonOp::Enable : ButtonOp::Disable); };
        enable(1178, !running && hasHistory);
        enable(1020, !running);
        enable(1165, !running && (m_showingResult || m_item.def.normalFlag));
        enable(1019, !running && !sub0 && !c.script().proficiencyPending && !c.script().detourActive && c.level() != 2);
        if (m_placement || designer) {
            enable(1020, false);
            enable(1019, false);
            enable(1165, false);
            if (designer)
                enable(1178, false);
        }
        // Menu states (spec 08 §5.2): typing disables Go To and enables Pause.
        sh.setElement(QStringLiteral("IDC_PAUSE"), running ? ButtonOp::Enable : ButtonOp::Disable);
        sh.setElement(QStringLiteral("IDC_GOTO"), running ? ButtonOp::Disable : ButtonOp::Enable);
        sh.setControl(12031, running ? ButtonOp::Hide : ButtonOp::Show);
        if (running)
            m_played = true;
        // Start is shown focused while idle once a lesson has been played; on entering the screen it is
        // drawn unfocused (round-6 LD9).
        if (!running && m_played)
            sh.setControlFocus(12031);
        // A running dictation lesson shows Repeat Audio (enabled) in the shared slot instead of Start Over.
        const bool dictating = running && m_item.flag(6);
        sh.setControl(1164, running && !dictating ? ButtonOp::Show : ButtonOp::Hide);
        if (running && !dictating)
            m_repeatGone = true; // after typing a non-dictation lesson the slot stays empty (RA-H)
        sh.setControl(1161, dictating || (!running && !m_repeatGone) ? ButtonOp::Show : ButtonOp::Hide);
        if (!running)
            enable(1161, false); // nothing to repeat yet
        else if (dictating)
            enable(1161, true);
        (void)firstDisplay;
    }

    // ---- starting, restarting, skipping
    void startPressed()
    {
        if (m_state == State::Typing)
            return;
        if (m_showingResult) {
            // The first press after a result only shows the next lesson's description.
            m_showingResult = false;
            m_runner.clear();
            m_repeatGone = false; // a new lesson is loaded: Repeat Audio's slot shows again (disabled)
            showEntryPanel();
            m_runner.showRestHands(m_item); // the hands stay at rest over the new description (HQ-1)
            updateButtons(false);           // ► follows the new lesson (disabled on a quiz)
            return;
        }
        Shell &sh = shell();
        if (m_item.gameLesson >= 4 && m_item.gameLesson != 11) {
            static const QHash<int, QString> scripts = {
                {4, "mvCham.fsc"}, {5, "mvFly.fsc"}, {6, "mvRace.fsc"}, {7, "mvSub.fsc"}, {8, "mvGroc.fsc"},
                {9, "mvSpace.fsc"}, {12, "mvPeng.fsc"}, {13, "mvCreLab.fsc"}};
            sh.navigate(scripts.value(m_item.gameLesson, QStringLiteral("mvLesson.fsc")));
            return;
        }
        if (m_item.windowType == 11) {
            sh.navigate(QStringLiteral("mvSpeedTst.fsc"));
            return;
        }
        if (!m_generated) {
            itembuilder::generateText(m_session, m_item);
            m_generated = true;
        }
        if (m_state == State::Idle && (m_item.flag(6) || m_item.flag(5)) && !m_secondPress) {
            // The first press only shows Mavis' message; the second starts typing.
            m_secondPress = true;
            // The first Start applies the "running" button states to History, Custom, Skip and Previous.
            for (int id : {1178, 1020, 1019, 1165})
                sh.setControl(id, ButtonOp::Disable);
            sh.setControlFocus(12031);
            m_runner.showRestHands(m_item);
            if (m_item.flag(6)) {
                showPanel(sh.str(53));
                sh.playVoiceId(3350 + m_session.rng().range(0, 2));
            } else {
                showPanel(m_item.rec.transcriptionText.isEmpty()
                              ? formatC(sh.str(41255), {m_item.exercise})
                              : m_item.rec.transcriptionText);
            }
            return;
        }
        m_secondPress = false;
        beginTyping();
    }

    void beginTyping()
    {
        Shell &sh = shell();
        hidePanel();
        m_state = State::Typing;
        LessonRunner::Options o;
        o.placement = m_placement;
        o.pie = !m_placement;
        if (m_item.windowType == 0)
            o.windowRect = QRect(114, 22, 410, 282); // the key-guide window
        o.appMode = sh.appMode();
        o.timeLimit = itembuilder::timeLimitSeconds(m_session, m_item);
        o.errorLimit = m_item.fromCourse ? 231 : m_item.rec.maxErrors;
        m_sections = {};
        m_checkpointIndex = 0;
        m_item.rec.title = m_item.rec.title;
        m_runner.begin(m_item, o);
        updateButtons(false);
        if (!m_item.flag(19))
            emit sh.warpCursorRequested(QPoint(o.windowRect.right() - 4, o.windowRect.bottom() - 4));
    }

    void startOver()
    {
        if (m_state != State::Typing && m_state != State::Idle)
            return;
        m_runner.clear();
        if (m_item.windowType <= 1 || !m_generated) {
            itembuilder::generateText(m_session, m_item); // intros and drills are regenerated
            m_item.recentSource = 0x1026; // the definition is rebuilt: no auto-advance marker
            m_generated = true;
        }
        beginTyping();
        m_runner.poseHandsAtStart();
    }

    void skip()
    {
        Course &c = course();
        if (!m_completedThis || !c.script().sub) {
            c.afterLesson(m_item.def, 0, 0, {});
        }
        // Skip on through the intro, drill and practice lessons.
        for (int guard = 0; guard < 20; ++guard) {
            const CurriculumRecord &next = c.current();
            if (next.valid && next.windowType() < 3 && next.normalFlag)
                c.afterLesson(next, 0, 0, {});
            else
                break;
        }
        c.chooseAdvancedSub();
        loadDefinition();
        m_repeatGone = false; // ► loads a lesson by press: the slot shows Repeat Audio disabled (spec 08 §5.2)
        showEntryPanel();
        updateButtons(false);
        m_session.save();
    }

    void previous()
    {
        course().previousLesson();
        loadDefinition();
        m_repeatGone = !m_item.flag(6); // empty, except for a dictation item
        showEntryPanel();
        updateButtons(false);
    }

    // ---- placement test (spec 04 §7)
    struct Section {
        quint32 keys = 0, errors = 0, startPos = 0;
        qint64 startTime = -1;
        qint64 firstSnap = 0; // TypingSession::firstTime() at the section start (it moves by paused time)
        double accThreshold = 0.80;
        int speedThreshold = 20;
        int passed = 0;
        bool init = false;
    };

    // Called before a key is judged: a checkpoint is evaluated by the first key typed while the
    // cursor stands on its position (spec 04 §7). Returns true when the test ended.
    bool placementKey(TypingSession &t)
    {
        if (!m_placement)
            return false;
        Section &s = m_sections;
        if (!s.init) {
            s.init = true;
            s.speedThreshold = m_session.mode() == 1 ? 150 : 20;
            s.startTime = t.firstTime();
            s.firstSnap = t.firstTime();
        }
        const QList<int> &cps = m_item.checkpoints;
        if (m_checkpointIndex >= cps.size() || t.position() < cps[m_checkpointIndex])
            return false;
        ++m_checkpointIndex;
        const quint32 keys = t.keystrokes() - s.keys;
        const quint32 errors = t.errors() - s.errors;
        const double acc = accuracyFraction(keys, errors);
        const quint32 chars = quint32(t.position()) - s.startPos;
        // Section time = now - section start, paused time excluded (spec 04 §7).
        const qint64 now = shell().now();
        const quint32 ms = quint32(qMax<qint64>(0, now - s.startTime - (t.firstTime() - s.firstSnap)));
        const quint32 speed = typingSpeed(m_session.mode(), chars, ms);
        const int adjusted = int(adjustedSpeed(speed, acc));
        const bool ok = acc >= s.accThreshold;
        if (ok)
            ++s.passed;
        if (ok && adjusted >= s.speedThreshold) {
            s.accThreshold += m_session.mode() == 1 ? 0.03 : 0.02;
            s.speedThreshold += m_session.mode() == 1 ? 20 : 5;
            s.keys = t.keystrokes();
            s.errors = t.errors();
            s.startPos = quint32(t.position());
            // The triggering key is the first keystroke (and time origin) of the next section.
            s.startTime = now;
            s.firstSnap = t.firstTime();
            return false;
        }
        // The failing checkpoint's key is still judged; the test ends right after it.
        m_runner.endAfterThisKey();
        return false;
    }

    void placementDone(const LessonResult &r)
    {
        LessonItem item = m_item;
        const int index = placementIndex(m_sections.passed);
        course().applyPlacement(index);
        evaluateLesson(m_session, item, r);
        // The record is written while the flag still holds 1; it is cleared in memory afterwards (spec 04 §7.1).
        m_session.save();
        course().setPlacementPending(false);
        const int mode = m_session.mode();
        const QStringList msgs = splitList(m_session.lessonObject(mode == 1 ? 9301 : 9300));
        showPanel(index < msgs.size() ? msgs[index] : QString());
        m_showingResult = true;
        static const int typingVoice[8] = {3287, 3288, 3288, 3289, 3292, 3294, 3290, 3295};
        static const int tenVoice[8] = {3287, 3288, 3288, 3290, 3291, 3291, 3291, 3295};
        shell().playVoiceId((mode == 1 ? tenVoice : typingVoice)[index]);
        m_placement = false;
        loadDefinition();
        m_state = State::Idle;
        updateButtons(false);
    }

    // ---- the end of a lesson
    void finishNow(LessonResult::End end)
    {
        const LessonResult r = m_runner.result(end);
        lessonEnded(r);
    }

    void lessonEnded(const LessonResult &r)
    {
        Shell &sh = shell();
        m_runner.finishDisplay(r.end != LessonResult::End::Quit, r.end == LessonResult::End::Completed, sh.appMode() == 3);
        m_state = State::Idle;
        m_completedThis = r.end == LessonResult::End::Completed;
        if (m_placement && r.end == LessonResult::End::Completed) {
            placementDone(r);
            return;
        }
        if (r.end == LessonResult::End::Quit && !m_placement) {
            // END LESSON from the pause box does not run the end-of-lesson step at all: nothing is
            // recorded (spec 04 §9.2). In designer mode the Yes/No box follows.
            if (sh.appMode() == 3) {
                designerEnd(r, Evaluation());
                return;
            }
            loadDefinition();
            m_repeatGone = true;
            showEntryPanel();
            updateButtons(false);
            // The closed pause box hands the focus to the (now hidden) typing window: Start is frame 0.
            sh.clearControlFocus();
            return;
        }
        const Evaluation e = evaluateLesson(m_session, m_item, r);
        m_session.save();
        if (!m_placement && m_item.windowType >= 2 && r.end == LessonResult::End::Completed)
            m_runner.showSpeedCounter(e.adjustedSpeed); // the final value appears at the end
        if (sh.appMode() == 3) {
            designerEnd(r, e);
            return;
        }
        const bool quit = r.end == LessonResult::End::Quit;
        const bool wasIntro = m_item.windowType == 0; // before the next lesson replaces the item
        const bool autoAdvanced = m_item.windowType <= 1 && !m_item.gameLesson && r.end == LessonResult::End::Completed
            && m_item.fromCourse && !m_item.isCustom() && sh.appMode() == 0;
        // A custom or replayed item leaves the course where it was; the next item is rebuilt either way.
        if (!quit && m_item.fromCourse && !m_item.isCustom())
            course().chooseAdvancedSub();
        loadDefinition();
        m_repeatGone = quit || !m_item.flag(6); // lesson end: empty slot, Repeat Audio disabled for a dictation item
        // A normally completed INTRO/DRILL loads the next definition at once: its recent-list entry then stores
        // the DRILL / PROF source marker (spec 04 §16.1).
        if (autoAdvanced && !m_placement && m_item.fromCourse)
            m_item.recentSource = m_item.windowType == 1 ? 0x1027 : m_item.windowType == 2 ? 0x1028 : 0x1026;
        if (quit || (wasIntro && e.text.isEmpty())) {
            showEntryPanel();
        } else {
            showPanel(e.text.isEmpty() ? descriptionText() : e.text);
            m_showingResult = !e.text.isEmpty() && r.end != LessonResult::End::Quit;
        }
        if (e.voiceId && sh.prefs().voice)
            sh.playVoiceId(e.voiceId);
        updateButtons(false);
        if (e.goalAchieved) {
            // DLG 132: the message with Ok and Print Certificate (spec 05 §7.8).
            const QString goalText = e.text;
            auto handler = std::make_shared<std::function<void(int)>>();
            *handler = [this, goalText, handler](int id) {
                if (id == 7514) {
                    printCertificate(shell(), true);
                    shell().showMessage(goalText, {1, 7514}, *handler);
                }
            };
            sh.showMessage(goalText, {1, 7514}, *handler);
        }
        if (e.tooManyFailures) {
            course().tooManyFailures = false;
            askTooManyFailures();
        }
    }

    // The end of a lesson tested from the designer (spec 05 §6.4).
    void designerEnd(const LessonResult &r, const Evaluation &e)
    {
        Shell &sh = shell();
        auto ask = [this, r]() {
            Shell &s2 = shell();
            s2.showMessage(s2.str(63693), {6, 7}, [this, r](int id) {
                Shell &s3 = shell();
                if (id == 6) {
                    s3.navigate(QStringLiteral("mvDesign.fsc"));
                    return;
                }
                s3.setAppMode(0);
                m_runner.clear();
                if (course().placementPending()) {
                    if (r.end == LessonResult::End::Quit) {
                        evaluateLesson(m_session, m_item, r); // the base end-of-lesson runs with outcome 2 only here
                        m_session.save();
                    }
                    s3.navigate(QStringLiteral("TryLesson"));
                    return;
                }
                loadDefinition();
                showEntryPanel();
                updateButtons(false);
            });
        };
        if (r.end == LessonResult::End::Completed && !e.text.isEmpty())
            sh.showMessage(e.text, {1}, [ask](int) { ask(); });
        else
            ask();
    }

    void askTooManyFailures()
    {
        Shell &sh = shell();
        Course &c = course();
        const bool high = c.script().chapter >= 4;
        const QString text = sh.str(41261) + sh.str(high ? 41262 : 41263);
        const std::vector<int> buttons = high ? std::vector<int>{2, 1280, 1281} : std::vector<int>{2, 1281};
        sh.showMessage(text, buttons, [this](int id) {
            Course &cc = course();
            if (id == 1280) {
                cc.script().chapter = 0;
                cc.script().failCount = 3;
                cc.setPlacementPending(true);
                shell().setAppMode(0);
                shell().navigate(QStringLiteral("TryLesson"));
                return;
            }
            if (id == 1281)
                ++cc.script().chapter;
            else
                cc.script().failCount = 3;
            loadDefinition();
            showEntryPanel();
            updateButtons(false);
        });
    }

    Session &m_session;
    LessonRunner m_runner;
    LessonItem m_item;
    State m_state = State::Idle;
    bool m_placement = false;
    bool m_generated = false;
    bool m_completedThis = false;
    bool m_secondPress = false;
    bool m_played = false, m_repeatGone = false;
    bool m_showingResult = false;
    Section m_sections;
    int m_checkpointIndex = 0;
    SpritePtr m_keyboard, m_panelBoard, m_panelText;
    QTimer m_tour;
    QList<TourRow> m_tourRows;
    QHash<int, bool> m_tourSaved;
    int m_tourRow = 0;
    qint64 m_tourStart = 0;
};

} // namespace

Feature *createLapTop(Shell &shell)
{
    return new LapTopFeature(shell);
}

} // namespace qe
