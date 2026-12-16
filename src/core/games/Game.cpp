// SPDX-License-Identifier: GPL-3.0-or-later
#include "games/Game.h"

#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QPainter>
#include <cmath>

namespace qe {

// ------------------------------------------------------------------- GameObj

GameObj::GameObj(Shell &shell, const QByteArray &flc, Kind kind, int z, int rate)
    : m_shell(shell), m_kind(kind), m_rate(qMax(1, rate))
{
    m_anim = std::make_unique<AnimSprite>(shell.stage(), flc, QPoint(0, 0), z);
    m_frameStart = shell.now();
    m_lastStart = m_frameStart;
    if (kind == Kind::Loop && m_restartDelayMs == 0)
        m_loop = true;
    if (kind == Kind::Mover)
        m_loop = true;
    if (kind == Kind::Gauge || kind == Kind::Single || kind == Kind::Pace) {
        m_started = false;
    }
}

void GameObj::setPos(double x, double y)
{
    m_x = x;
    m_y = y;
    m_anim->setPosition(QPoint(int(x), int(y)));
}

void GameObj::setVisible(bool v)
{
    m_visible = v;
    m_anim->setVisible(v);
}

void GameObj::start()
{
    m_started = true;
    m_frameStart = m_shell.now();
}

void GameObj::stop()
{
    m_started = false;
}

void GameObj::restart()
{
    m_anim->setFrame(0);
    m_frameChanged = true;
    start();
    m_lastStart = m_shell.now();
}

void GameObj::setPath(double x, double y, double tx, double ty, double travelSeconds)
{
    m_x = x;
    m_y = y;
    m_tx = tx;
    m_ty = ty;
    if (!m_manualVelocity) {
        const double dx = tx - x, dy = ty - y;
        if (qAbs(dx) >= qAbs(dy)) {
            m_vx = dx >= 0 ? 2 : -2;
            m_vy = qAbs(dx) > 0 ? 2.0 * dy / qAbs(dx) : 0;
        } else {
            m_vy = dy >= 0 ? 2 : -2;
            m_vx = 2.0 * dx / qAbs(dy);
        }
    }
    if (tx != x)
        m_stepInterval = qMax(1, qAbs(int(travelSeconds * 1000 / (tx - x))));
    m_anim->setPosition(QPoint(int(m_x), int(m_y)));
}

void GameObj::setGaugeValue(int percent)
{
    percent = qBound(0, percent, 100);
    const int n = m_anim->frameCount();
    const int target = n * percent / 100;
    if (target != m_target) {
        m_target = target;
        m_started = true;
    }
}

void GameObj::setPace(int speedPct, int progressPct)
{
    const int n = m_anim->frameCount();
    const int dead = progressPct < 25 ? 3 : progressPct < 60 ? 2 : 0;
    int k = int((n / 2) * qMax(0, speedPct) / 100);
    if (k > n)
        k = n - 1;
    const int target = qBound(0, n - k, n - 1);
    if (qAbs(target - m_anim->frame()) > dead) {
        m_target = target;
        m_started = true;
    }
}

void GameObj::advanceFrames(qint64 now)
{
    if (!m_started || m_anim->frameCount() <= 1)
        return;
    const int delay = qMax(1, m_anim->frameDelayMs() * 100 / m_rate);
    while (now - m_frameStart >= delay) {
        m_frameStart += delay;
        int f = m_anim->frame() + 1;
        if (f >= m_anim->frameCount()) {
            if (m_loop) {
                f = 0;
            } else {
                f = m_anim->frameCount() - 1;
                m_started = false;
            }
        }
        m_anim->setFrame(f);
        m_frameChanged = true;
        if (!m_started)
            break;
    }
}

int GameObj::update(qint64 now)
{
    if (m_pause > 0)
        return 0;
    switch (m_kind) {
    case Kind::Plain:
        advanceFrames(now);
        return 0;
    case Kind::OneShot: {
        if (!m_started)
            return 0;
        const bool was = m_started;
        advanceFrames(now);
        if (was && !m_started) {
            if (m_hideWhenDone)
                setVisible(false);
            return 1;
        }
        return 0;
    }
    case Kind::Loop: {
        if (m_restartDelayMs > 0) {
            if (!m_started && now > m_lastStart + m_restartDelayMs) {
                m_anim->setFrame(0);
                setVisible(true);
                start();
                m_lastStart = now;
            }
            const bool was = m_started;
            advanceFrames(now);
            if (was && !m_started)
                setVisible(false);
            return 0;
        }
        advanceFrames(now);
        return 0;
    }
    case Kind::Single:
        if (m_started) {
            m_started = false;
            return m_anim->frame() == m_anim->frameCount() - 1 ? 1 : 0;
        }
        return 0;
    case Kind::Gauge: {
        if (!m_started)
            return 0;
        int f = m_anim->frame();
        if (f == m_target) {
            m_started = false;
            return 0;
        }
        f += f < m_target ? 1 : -1;
        m_anim->setFrame(f);
        setVisible(true); // a gauge shows itself once it steps (spec 06p1 §1.3)
        if (f >= m_anim->frameCount() - 1)
            return 1;
        return 0;
    }
    case Kind::Pace: {
        if (!m_started)
            return 0;
        int f = m_anim->frame();
        if (f == m_target) {
            m_started = false;
            return 0;
        }
        f += f < m_target ? 1 : -1;
        m_anim->setFrame(f);
        const int n = m_anim->frameCount();
        if (f < m_target && f == n / 2 - 1)
            return 1;
        if (f == n / 2 - 4)
            return 2;
        return 0;
    }
    case Kind::Mover: {
        advanceFrames(now);
        if (!m_visible || !m_started)
            return 0;
        if (m_frameChanged && now > m_nextStep) {
            m_nextStep = now + m_stepInterval;
            m_x += m_vx;
            m_y += m_vy;
            m_anim->setPosition(QPoint(int(m_x), int(m_y)));
            m_frameChanged = false;
        }
        if (hit)
            return 2;
        if ((m_vx > 0 && m_x >= m_tx) || (m_vx < 0 && m_x <= m_tx) || (m_vy < 0 && m_y <= m_ty) || (m_vy > 0 && m_y >= m_ty))
            return 1;
        return 0;
    }
    }
    return 0;
}

// ----------------------------------------------------------- SingleLineWindow

SingleLineWindow::SingleLineWindow(Stage &stage, const QRect &rect, const QColor colours[5], bool overstrike)
    : m_stage(stage), m_rect(rect), m_overstrike(overstrike)
{
    for (int i = 0; i < 5; ++i)
        m_c[i] = colours[i];
    m_sprite = std::make_shared<Sprite>();
    m_sprite->image = QImage(rect.size(), QImage::Format_ARGB32_Premultiplied);
    m_sprite->image.fill(m_c[4]);
    m_sprite->source = m_sprite->image.rect();
    m_sprite->pos = rect.topLeft();
    m_sprite->z = 60;
    m_sprite->passThrough = true;
    m_stage.add(m_sprite);
}

SingleLineWindow::~SingleLineWindow()
{
    m_stage.remove(m_sprite);
}

void SingleLineWindow::setVisible(bool v)
{
    m_sprite->visible = v;
    m_stage.touch();
}

void SingleLineWindow::setCaretOn(bool on)
{
    if (on == m_caretOn)
        return;
    m_caretOn = on;
    m_blinkRedraw = true;
    update(m_lastText, m_lastTyped, m_lastRestart, m_lastShowCaret);
    m_blinkRedraw = false;
}

void SingleLineWindow::update(const QString &text, const QString &typedRow, bool restartColour, bool showCaret)
{
    m_lastText = text;
    m_lastTyped = typedRow;
    m_lastRestart = restartColour;
    m_lastShowCaret = showCaret;
    if (!m_blinkRedraw)
        m_caretOn = true; // a keystroke restarts the blink
    QImage &img = m_sprite->image;
    img.fill(m_c[4]);
    QPainter p(&img);
    p.setFont(Fonts::font(Fonts::TypingSmall));
    const int cw = 8, lh = 16;
    if (m_oneWord) {
        // Row 0 holds the word, row 1 what was typed; both start one cell in (spec 06p1 §1.8).
        const int typedLen = int(typedRow.size());
        auto put = [&](int x, int y, QChar c, const QColor &col) {
            if (c == QLatin1Char(' '))
                return;
            p.setPen(col);
            p.drawText(QRect(x, y, cw, lh), Qt::AlignCenter, QString(c));
        };
        const int rowY = m_overstrike ? 0 : lh;
        for (int i = 0; i < text.size(); ++i)
            put(cw * (i + 1), 0, text[i], m_c[restartColour ? 1 : 0]);
        for (int i = 0; i < typedLen; ++i)
            put(cw * (i + 1), rowY, typedRow[i], m_c[i < text.size() && typedRow[i] == text[i] ? 2 : 3]);
        if (showCaret && m_caretOn)
            p.fillRect(cw * (typedLen + 1), rowY + lh - lh / 10 + 1, cw, 4, Qt::white); // 1 px lower than the lines of the big windows (round 5, CO1b)
        p.end();
        m_stage.touch();
        return;
    }
    const int C = m_rect.width() / cw - 2;
    const int typed = int(typedRow.size());
    const int X = m_rect.width() / 2;
    const int s = typed <= C / 2 ? 0 : typed - C / 2;
    int offset = X - (typed + 2) * cw;
    if (typed == 0)
        offset += cw;
    offset = qMax(0, offset);
    const int x0 = cw + offset;
    auto glyph = [&](int x, int y, QChar c, const QColor &col) {
        if (c == QLatin1Char(' '))
            return;
        if (c == QLatin1Char('\r') || c == QLatin1Char('\n') || c == QLatin1Char('\t'))
            c = QLatin1Char(' ');
        p.setPen(col);
        p.drawText(QRect(x, y, cw, lh), Qt::AlignCenter, QString(c));
    };
    for (int i = s; i < text.size() && i - s < 50; ++i)
        glyph(x0 + (i - s) * cw, lh, text[i], m_c[restartColour ? 1 : 0]);
    const int typedY = m_overstrike ? lh : 2 * lh;
    for (int i = s; i < typed; ++i) {
        const bool right = i < text.size() && typedRow[i] == text[i];
        QChar c = typedRow[i];
        if (c == QLatin1Char('\r'))
            c = QChar(0xB6);
        glyph(x0 + (i - s) * cw, typedY, c, m_c[right ? 2 : 3]);
    }
    // The caret sits under the next character: X before the first key (the first character is
    // shifted one cell then), X - cw afterwards; its top is the typed row's cell bottom row.
    // After the first typed key the caret stays at X - cw for the rest of the game, also after a
    // Backspace back to the start (spec 06p1 §1.8); Space Junk's narrow window clamps it to 138.
    if (typed > 0)
        m_keyed = true;
    int caretX = m_keyed ? X - cw : X;
    if (caretX < 132)
        caretX = 138;
    if (showCaret && m_caretOn)
        p.fillRect(caretX, typedY + lh - lh / 10, cw, 4, Qt::white);
    p.end();
    m_stage.touch();
}

// -------------------------------------------------------------------- GameBase

GameBase::GameBase(Shell &shell, int gameId, const QString &script) : Feature(shell), m_script(script), m_gameId(gameId)
{
    m_updateTimer.setInterval(16);
    connect(&m_updateTimer, &QTimer::timeout, this, &GameBase::tick);
    m_secondTimer.setInterval(1000);
    connect(&m_secondTimer, &QTimer::timeout, this, [this]() {
        if (!m_running || m_paused)
            return;
        if (m_countdown && m_remaining > 0)
            --m_remaining;
        drawCountdown();
        onSecond();
        if (m_countdown && m_remaining == 0) {
            m_countdown = false;
            forceEnd(3);
        }
    });
    m_introTimer.setSingleShot(true);
    m_introTimer.setInterval(100);
    connect(&m_introTimer, &QTimer::timeout, this, [this]() {
        if (m_introVoice)
            this->shell().playVoiceId(m_introVoice);
    });
}

GameBase::~GameBase() = default;

Assets &GameBase::assets() { return shell().assets(); }
Session &GameBase::session() { return *shell().session(); }
int GameBase::mode() const { return m_item.rec.mode; }
qint64 GameBase::now() const { return shell().now(); }
int GameBase::randomInt(int a, int b) { return shell().session()->rng().range(a, b); }

int GameBase::goal() const
{
    const int g = m_item.rec.targetSpeed;
    return g;
}

quint32 GameBase::speed() const
{
    return typingSpeed(mode(), quint32(m_typing.position()), m_typing.elapsedMs());
}

int GameBase::adjusted() const
{
    return int(adjustedSpeed(speed(), accuracyFraction(quint32(m_typing.position()), m_typing.errors())));
}

QString GameBase::prepareText(const QString &text)
{
    QString t;
    for (const QChar c : text)
        t += (c.unicode() < 32 || c.unicode() > 127) ? QLatin1Char(' ') : c;
    while (t.endsWith(QLatin1Char(' ')))
        t.chop(1);
    return t;
}

GameObj *GameBase::add(const QByteArray &flc, GameObj::Kind kind, int z, int rate, const QPoint &pos, bool visible)
{
    auto o = std::make_unique<GameObj>(shell(), flc, kind, z, rate);
    o->setPos(pos.x(), pos.y());
    o->setVisible(visible);
    GameObj *raw = o.get();
    m_objects.push_back(std::move(o));
    return raw;
}

void GameBase::start()
{
    Shell &sh = shell();
    sh.applyGameState();
    Session &s = session();
    // The lesson item: a fresh one in the Game Hall, the course's own in course mode.
    if (s.pendingLesson) {
        // A custom lesson of a game type (spec 05 §6.4): its text is stored in the record.
        m_item = itembuilder::custom(s, *s.pendingLesson, s.pendingReplay);
        s.designerGame = s.pendingLesson;
        s.pendingLesson.reset();
    } else if (sh.appMode() == 3 && s.designerGame) {
        m_item = itembuilder::custom(s, *s.designerGame, false);
    } else if (sh.appMode() == 2 || sh.appMode() == 1) {
        m_item = itembuilder::gameHall(s, m_gameId);
        itembuilder::generateText(s, m_item);
    } else {
        const CurriculumRecord &rec = s.course().current();
        m_item = itembuilder::course(s, rec);
        itembuilder::generateText(s, m_item);
    }
    configure(m_item);
    m_text = prepareText(m_item.rec.text);
    TypingSession::Config cfg;
    cfg.text = m_text;
    cfg.mode = mode();
    cfg.stopOnError = m_item.flag(0);
    cfg.restartWord = m_item.flag(3);
    cfg.backspaceSetting = !m_item.option(9);
    cfg.errorLimit = m_item.rec.maxErrors ? m_item.rec.maxErrors : qMax(1, int(m_text.size()) / 2);
    m_typing.start(cfg);
    m_running = true;
    m_outcome = 0;
    setup();
    m_updateTimer.start();
    m_secondTimer.start();
    m_introTimer.start();
}

void GameBase::shutdown()
{
    m_updateTimer.stop();
    m_secondTimer.stop();
    m_running = false;
    if (m_countdownSprite) {
        shell().stage().remove(m_countdownSprite);
        m_countdownSprite.reset();
    }
    m_objects.clear();
    delete m_line;
    m_line = nullptr;
    shell().stopMusic();
}

void GameBase::startTimer(int seconds)
{
    // The clock starts at the player's first keystroke; until then nothing is shown (spec 06p1 §1.5).
    m_pendingSeconds = seconds;
    m_countdown = false;
    m_remaining = -1;
    drawCountdown();
}

void GameBase::showCountdown(const QPoint &pos, int foregroundIndex, int backgroundIndex)
{
    m_cdFgIdx = foregroundIndex;
    m_cdBgIdx = backgroundIndex;
    showCountdown(pos, QColor(Qt::white), QColor(Qt::black));
}

void GameBase::hideCountdown()
{
    m_cdFg = QColor();
    if (m_countdownSprite)
        m_countdownSprite->visible = false;
    shell().stage().touch();
}

void GameBase::showCountdown(const QPoint &pos, const QColor &foreground, const QColor &background)
{
    m_cdPos = pos;
    m_cdFg = foreground;
    m_cdBg = background;
    drawCountdown();
}

void GameBase::drawCountdown()
{
    if (!m_cdFg.isValid())
        return; // no display requested
    if (m_cdFgIdx >= 0) {
        const Palette &pal = shell().stage().palette();
        m_cdFg = QColor(pal[size_t(m_cdFgIdx)]);
        m_cdBg = QColor(pal[size_t(m_cdBgIdx)]);
    }
    if (m_remaining < 0) {
        if (m_countdownSprite)
            m_countdownSprite->visible = false;
        return;
    }
    const QString text = QStringLiteral("%1:%2").arg(m_remaining / 60, 2, 10, QLatin1Char('0')).arg(m_remaining % 60, 2, 10, QLatin1Char('0'));
    QFont f = Fonts::font(Fonts::Arial);
    QImage img(QSize(40, 14), QImage::Format_ARGB32_Premultiplied);
    img.fill(m_cdBg);
    QPainter p(&img);
    p.setFont(f);
    p.setPen(m_cdFg);
    p.drawText(QRect(0, 0, 40, 14), Qt::AlignCenter, text);
    p.end();
    if (!m_countdownSprite) {
        m_countdownSprite = std::make_shared<Sprite>();
        m_countdownSprite->pos = m_cdPos;
        m_countdownSprite->z = 70;
        m_countdownSprite->passThrough = true;
        shell().stage().add(m_countdownSprite);
    }
    m_countdownSprite->image = img;
    m_countdownSprite->source = img.rect();
    m_countdownSprite->visible = true;
    shell().stage().touch();
}

void GameBase::stopTimer()
{
    m_countdown = false;
}

void GameBase::tick()
{
    if (m_paused)
        return;
    const qint64 t = now();
    if (m_line && t - m_caretToggle >= 530) {
        m_caretToggle = t;
        m_caretState = !m_caretState;
        m_line->setCaretOn(m_caretState);
    }
    update(t);
    for (auto &o : m_objects)
        o->update(t);
}

bool GameBase::keyPress(QKeyEvent *e)
{
    if (!m_running || m_paused || m_ended)
        return false;
    if (e->key() == Qt::Key_Escape)
        return false;
    if (e->modifiers() & (Qt::AltModifier | Qt::ControlModifier))
        return true;
    ushort k = 0;
    if (e->key() == Qt::Key_Backspace)
        k = 8;
    else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
        k = 13;
    else if (!e->text().isEmpty() && e->text()[0].isPrint())
        k = e->text()[0].unicode();
    else
        return true;
    // The hook may change the target text (Creature Lab), so the expected character is read after it.
    if (!onKeyBefore(k, m_typing.expected()))
        return true;
    if (m_pendingSeconds > 0) {
        m_countdown = true;
        m_remaining = m_pendingSeconds;
        m_pendingSeconds = 0;
        drawCountdown();
    }
    const QChar want = m_typing.expected();
    const bool correct = k != 8 && QChar(k) == want;
    const TypingSession::Outcome out = m_typing.key(k, now());
    if (!out.accepted)
        return true;
    onKeyAfter(k, correct);
    keyDone(out);
    return true;
}

void GameBase::keyDone(const TypingSession::Outcome &out)
{
    if (out.end == TypingSession::End::Completed)
        forceEnd(5);
    else if (out.end == TypingSession::End::TooManyErrors)
        forceEnd(4);
}

void GameBase::forceEnd(int outcome)
{
    if (m_ended)
        return;
    m_ended = true;
    m_running = false;
    m_outcome = outcome;
    m_secondTimer.stop();
    runEnd(outcome);
}

QString GameBase::resultText()
{
    LessonResult r;
    r.end = m_outcome == 3 ? LessonResult::End::TimeExpired : m_outcome == 4 ? LessonResult::End::TooManyErrors : LessonResult::End::Completed;
    r.keystrokes = m_typing.keystrokes();
    r.errors = m_typing.errors();
    r.chars = quint32(m_typing.position());
    r.elapsedMs = m_typing.elapsedMs();
    r.typed = m_typing.typed();
    r.intervals = m_typing.intervals();
    r.appMode = shell().appMode();
    const Evaluation e = evaluateLesson(session(), m_item, r);
    session().save();
    if (!e.text.isEmpty())
        return e.text;
    return m_outcome == 3 ? shell().str(7300) : m_outcome == 4 ? shell().str(7303) : QString();
}

void GameBase::showEndDialog(const QString &text)
{
    Shell &sh = shell();
    if (m_line)
        m_line->setCaretOn(false); // the box takes the focus: no caret behind it (spec 04 §6.2)
    const int appMode = sh.appMode();
    if (appMode == 2 || appMode == 3) {
        // Style 0: Replay / End Game.
        sh.showMessage(text, {1271, 1145}, [this, &sh, appMode](int id) {
            if (id == 1271)
                sh.navigate(m_script);
            else
                sh.navigate(appMode == 3 ? QStringLiteral("mvDesign.fsc") : QStringLiteral("mvGmHl.fsc"));
        });
    } else {
        sh.showMessage(text, {1}, [&sh](int) { sh.navigate(QStringLiteral("mvLesson.fsc")); });
    }
}

void GameBase::pause()
{
    if (!m_running || m_paused)
        return;
    m_paused = true;
    m_pauseStart = now();
    for (auto &o : m_objects)
        o->pause();
    onPaused(true);
    if (m_line)
        m_line->setCaretOn(false); // no caret while the pause box is open (round-7 GP2)
    shell().showMessage(shell().str(6280), {1274, 1275, 1145}, [this](int id) {
        m_paused = false;
        for (auto &o : m_objects)
            o->unpause();
        if (id == 1275) {
            shell().navigate(m_script);
            return;
        }
        if (id == 1145) {
            shell().stopMusic();
            const int appMode = shell().appMode();
            shell().navigate(appMode == 2 ? QStringLiteral("mvGmHl.fsc") : appMode == 3 ? QStringLiteral("mvDesign.fsc") : QStringLiteral("mvLesson.fsc"));
            return;
        }
        m_typing.shiftTimes(now() - m_pauseStart);
        onPaused(false);
        if (m_line)
            m_line->setCaretOn(true);
    }, 1275); // the game pause boxes open with START OVER focused (round-7 GP1)
}

void GameBase::applicationActivated(bool active)
{
    if (!active)
        pause();
}

} // namespace qe
