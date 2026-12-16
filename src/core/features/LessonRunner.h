// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "features/TypingWindow.h"
#include "gfx/AnimSprite.h"
#include "lessons/Evaluation.h"
#include "lessons/ItemBuilder.h"
#include "lessons/TypingSession.h"

#include <QKeyEvent>
#include <QObject>
#include <QTimer>

#include <functional>
#include <memory>

namespace qe {

class Shell;
class Session;

// Runs one typed item on a screen: the typing window (or the key-guide window), the
// guide hands, the meters, the countdown and the error sound (spec 04 §6, §10). The
// lesson screen, the Practice area and the Speed Test area all use it.
class LessonRunner : public QObject
{
    Q_OBJECT
public:
    struct Options {
        QRect windowRect = QRect(112, 22, 412, 278);
        bool pie = true;            // progress pie (lesson screen only)
        bool placement = false;
        int appMode = 0;
        int timeLimit = 0;          // seconds, 0 for none
        int errorLimit = 231;
        bool speedTick = false;     // Practice / Speed Test: the speed counter follows a one-second tick
    };

    LessonRunner(Shell &shell, Session &session, QObject *parent = nullptr);
    ~LessonRunner() override;

    // Start typing `item` (its text is already generated).
    void begin(LessonItem &item, const Options &options);
    // Remove everything the runner shows.
    void clear();
    // Guide hands at rest on the keyboard, before any typing begins (dictation waiting for the second Start).
    void showRestHands(const LessonItem &item);
    // End panels of Practice and Speed Test: the speed counter goes blank; a speed test also drops the hands.
    void hideSpeedCounter();
    void removeHands() { m_leftHand.reset(); m_rightHand.reset(); }
    // See LessonRunner::finishDisplay: keep the meters and hands, drop the typing window.
    void finishDisplay(bool resetHands, bool fullPie = false, bool keepWindow = false); // keepWindow: the designer's Yes/No box opens over the window
    bool running() const { return m_running; }

    // Keyboard input from the shell; returns true when the key was used.
    bool keyPress(QKeyEvent *e);
    // The PAUSE action / Esc: asks Resume / Start Over / End. `onChoice` receives
    // 1274, 1275 or 1146-1148 (end).
    void pause(int endButtonId, int stringId, std::function<void(int)> onChoice);
    // The same with the message text given (practice pause formats it, spec 04 §9.7).
    void pauseWithText(int endButtonId, const QString &text, std::function<void(int)> onChoice);
    void resumeAfterPause(qint64 pausedMs);
    // End the run now as completed (the placement test stops at a failed checkpoint).
    void endEarly() { finish(LessonResult::End::Completed); }
    // End the run right after the key being handled is judged (the placement test's failed checkpoint, spec 04 §7).
    void endAfterThisKey() { m_endAfterKey = true; }
    // Start Over poses the hands for the first character even in a hidden-text lesson (spec 04 §6.3).
    void poseHandsAtStart();

    // Called when the lesson ended (completed, time expired, too many errors).
    std::function<void(const LessonResult &)> onEnd;
    // After every keystroke (for the placement test's checkpoints and the like).
    std::function<void(TypingSession &)> onKey;
    // Before a key is judged; returning true means the run ended and the key is dropped.
    std::function<bool(TypingSession &)> onBeforeKey;

    TypingSession &typing() { return m_typing; }
    const LessonItem &item() const { return *m_item; }
    LessonResult result(LessonResult::End end) const;
    // Replays the current dictation cue (Ctrl+R, button 1161).
    void replayCue() { playCue(); }
    // Live adjusted speed from (position, errors) and the elapsed time.
    int liveAdjustedSpeed() const;
    // The numbers as they stood before the last keystroke was judged (the live meters lag one key, spec 04 §9.1).
    struct LiveStats {
        quint32 chars = 0, ms = 0, keystrokes = 0, errors = 0;
    };
    LiveStats liveStats() const { return m_liveStats; }
    void updateLiveSpeed(qint64 t);
    void startClockNow();
    int m_liveSpeed = 0;
    LiveStats m_liveStats;
    // Used by the placement test: restart the live meters' section.
    void showSpeedCounter(int value);

private:
    void createHands(const LessonItem &item);
    void finish(LessonResult::End end);
    void updateDisplay();
    void updateHands();
    void updatePie();
    void updateCountdown();
    void tick();
    // Dictation (spec 04 §5.5): cue k plays Sound.res base + k.
    void playCue();
    void advanceCue();
    void drawDigits(QList<SpritePtr> &sprites, const QString &digits, const QPoint &origin, bool hideLeadingZeros);

    Shell &m_shell;
    Session &m_session;
    LessonItem *m_item = nullptr;
    Options m_o;
    TypingSession m_typing;
    std::unique_ptr<TypingWindow> m_window;
    SpritePtr m_guide;                 // key-guide window sprite
    std::unique_ptr<AnimSprite> m_leftHand, m_rightHand;
    std::unique_ptr<AnimSprite> m_pie;
    QList<SpritePtr> m_countdown, m_speed;
    SpritePtr m_colon;
    QTimer m_timer, m_blink;
    bool m_running = false;
    bool m_endAfterKey = false;
    bool m_forcePose = false;
    bool m_tryAgain = false;
    int m_cue = -1;                    // index of the dictation cue played last
    bool m_speedGauge = true;
    int m_pieCounter = 0;
    qint64 m_pauseStart = 0;
    KeyMap::Kind m_keyboard = KeyMap::Standard;
};

} // namespace qe
