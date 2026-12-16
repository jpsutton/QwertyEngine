// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "features/TypingWindow.h"
#include "gfx/AnimSprite.h"
#include "lessons/Evaluation.h"
#include "lessons/ItemBuilder.h"
#include "lessons/TypingSession.h"
#include "shell/Feature.h"
#include "shell/Shell.h"

#include <QTimer>

#include <functional>
#include <memory>
#include <vector>

namespace qe {

class Shell;
class Session;

// An animated game object (spec 06p1 §1.3): an FLC sprite with wall-clock frame
// timing, an optional step motion, and a kind that decides what update() reports.
class GameObj
{
public:
    enum class Kind { Plain, OneShot, Loop, Single, Gauge, Mover, Pace };

    GameObj(Shell &shell, const QByteArray &flc, Kind kind, int z, int rate = 100);

    bool valid() const { return m_anim && m_anim->valid(); }
    Kind kind() const { return m_kind; }
    AnimSprite &anim() { return *m_anim; }

    // Position as reals (movers move by fractions).
    void setPos(double x, double y);
    double x() const { return m_x; }
    double y() const { return m_y; }
    void setVisible(bool v);
    bool visible() const { return m_visible; }
    void setRate(int percent) { m_rate = qMax(1, percent); }
    void setZ(int z) { m_anim->setZ(z); }
    int frame() const { return m_anim->frame(); }
    int frameCount() const { return m_anim->frameCount(); }
    QRect bounds() const { return QRect(int(m_x), int(m_y), m_anim->size().width(), m_anim->size().height()); }

    void start();                 // let the sprite animate
    void stop();                  // hold the frame
    void restart();               // frame 0 + start
    void setFrame(int f) { m_anim->setFrame(f); m_frameChanged = true; }
    bool started() const { return m_started; }
    void setLoop(bool l) { m_loop = l; }
    void setHideWhenDone(bool h) { m_hideWhenDone = h; }
    void setRestartDelay(int ms) { m_restartDelayMs = ms; }

    // Mover (spec 06p1 §1.3).
    void setPath(double x, double y, double tx, double ty, double travelSeconds);
    void setVelocity(double vx, double vy) { m_vx = vx; m_vy = vy; m_manualVelocity = true; }
    double vx() const { return m_vx; }
    double vy() const { return m_vy; }
    void setStepInterval(int ms) { m_stepInterval = ms; }
    bool hit = false;

    // Gauge / single frame.
    void setGaugeValue(int percent);
    void setPace(int speedPct, int progressPct);

    // Returns an event code: 0 none, 1/2 kind specific.
    int update(qint64 now);

    // Pause nesting.
    void pause() { ++m_pause; }
    void unpause() { if (m_pause > 0) --m_pause; }

private:
    void advanceFrames(qint64 now);

    Shell &m_shell;
    std::unique_ptr<AnimSprite> m_anim;
    Kind m_kind;
    double m_x = 0, m_y = 0;
    int m_rate = 100;
    bool m_started = false, m_visible = true, m_loop = false, m_hideWhenDone = false;
    qint64 m_frameStart = 0;
    int m_pause = 0;
    bool m_frameChanged = false;
    // mover
    double m_vx = 0, m_vy = 0, m_tx = 0, m_ty = 0;
    int m_stepInterval = 20;
    qint64 m_nextStep = 0;
    bool m_manualVelocity = false;
    int m_lastStepFrame = -1;
    // loop with restart delay
    int m_restartDelayMs = 0;
    qint64 m_lastStart = 0;
    // gauge / pace
    int m_target = 0;
    bool m_midReported = false;
};

// The single-line typing window of the games (spec 06p1 §1.8), drawn into a sprite.
class SingleLineWindow
{
public:
    SingleLineWindow(Stage &stage, const QRect &rect, const QColor colours[5], bool overstrike);
    ~SingleLineWindow();
    void update(const QString &text, const QString &typedRow, bool restartColour, bool showCaret = true);
    void setVisible(bool v);
    // The caret blinks (the game's tick toggles it).
    void setCaretOn(bool on);
    // The one-word window of Check-Out Time: the word left-aligned, one cell in, typed row under it.
    void setOneWord(bool on) { m_oneWord = on; }

private:
    Stage &m_stage;
    QString m_lastText, m_lastTyped;
    bool m_oneWord = false, m_lastRestart = false, m_lastShowCaret = true, m_caretOn = true, m_blinkRedraw = false, m_keyed = false;
    QRect m_rect;
    QColor m_c[5];
    bool m_overstrike;
    SpritePtr m_sprite;
};

// The base of the typing games (spec 06p1 §1.5): item, typing core, music, voice,
// timers, pause, end dialog.
class GameBase : public Feature
{
    Q_OBJECT
public:
    GameBase(Shell &shell, int gameId, const QString &script);
    ~GameBase() override;

    void start() override;
    void shutdown() override;
    bool keyPress(QKeyEvent *e) override;
    void pause() override;
    void applicationActivated(bool active) override;

protected:
    // Hooks for the games.
    virtual void setup() = 0;                      // build objects (after item and text exist)
    virtual void update(qint64 now) { Q_UNUSED(now) }  // per 60 Hz tick
    virtual bool onKeyBefore(ushort typed, QChar expected) { Q_UNUSED(typed) Q_UNUSED(expected) return true; }
    virtual void onKeyAfter(ushort typed, bool correct) { Q_UNUSED(typed) Q_UNUSED(correct) }
    virtual void onSecond() {}
    virtual void onPaused(bool paused) { Q_UNUSED(paused) }
    // The game has ended with `outcome` (2 quit, 3 time, 4 errors, 5 completed): run the end sequence and
    // call finishWithDialog() when done.
    virtual void runEnd(int outcome) = 0;
    virtual void configure(LessonItem &item) { Q_UNUSED(item) }  // game-specific item flags
    virtual QString prepareText(const QString &text);

    // Services.
    GameObj *add(const QByteArray &flc, GameObj::Kind kind, int z, int rate, const QPoint &pos, bool visible = true);
    QByteArray anim(int id) { return assets().data(QStringLiteral("anim.res"), id); }
    Assets &assets();
    Session &session();
    TypingSession &typing() { return m_typing; }
    LessonItem &item() { return m_item; }
    int mode() const;
    int goal() const;                         // Gk
    quint32 speed() const;                    // S
    int adjusted() const;                     // Sa
    qint64 now() const;
    void startTimer(int seconds);             // countdown, 0 = unlimited
    void stopTimer();
    // The MM:SS display of the countdown timer (spec 06p1 §1.3), drawn while a time limit runs.
    void showCountdown(const QPoint &pos, const QColor &foreground, const QColor &background);
    // The same, with colours taken from screen palette entries (resolved at every draw).
    void showCountdown(const QPoint &pos, int foregroundIndex, int backgroundIndex);
    void hideCountdown();
    int remainingSeconds() const { return m_remaining; }
    void forceEnd(int outcome);
    void showEndDialog(const QString &text);
    QString resultText();                     // the standard lesson result text
    int outcome() const { return m_outcome; }
    bool running() const { return m_running; }
    bool paused() const { return m_paused; }
    void playTheme(const QString &file) { shell().playMusic(file, true); }
    void playOnce(const QString &file) { shell().playMusic(file, false); }
    void effect(const QString &container, const QString &name) { shell().playEffectNamed(container, name); }
    void effectId(const QString &container, int id) { shell().playEffect(id, container); }
    int randomInt(int a, int b);

    std::vector<std::unique_ptr<GameObj>> m_objects;
    QString m_text;              // the prepared text
    QString m_script;
    int m_gameId;
    int m_introVoice = 0;
    SingleLineWindow *m_line = nullptr;

private:
    void tick();
    void keyDone(const TypingSession::Outcome &out);

    TypingSession m_typing;
    LessonItem m_item;
    QTimer m_updateTimer, m_secondTimer, m_introTimer;
    bool m_running = false, m_paused = false;
    int m_outcome = 0;
    int m_remaining = -1, m_pendingSeconds = 0, m_cdFgIdx = -1, m_cdBgIdx = -1;
    bool m_countdown = false;
    qint64 m_caretToggle = 0;
    bool m_caretState = true;
    void drawCountdown();
    SpritePtr m_countdownSprite;
    QPoint m_cdPos;
    QColor m_cdFg, m_cdBg;
    qint64 m_pauseStart = 0;
    bool m_ended = false;
};

void registerGames(Shell &shell);

} // namespace qe
