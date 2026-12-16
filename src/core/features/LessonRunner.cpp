// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/LessonRunner.h"

#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Shell.h"
#include "shell/Text.h"

namespace qe {

LessonRunner::LessonRunner(Shell &shell, Session &session, QObject *parent) : QObject(parent), m_shell(shell), m_session(session)
{
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, &LessonRunner::tick);
    m_blink.setInterval(530); // the system caret blink rate
    connect(&m_blink, &QTimer::timeout, this, [this]() {
        static bool on = true;
        on = !on;
        if (m_window && m_running)
            m_window->setCaretOn(on && !m_shell.dialogOpen()); // no caret while a box has the focus
    });
}

LessonRunner::~LessonRunner()
{
    clear();
}

void LessonRunner::clear()
{
    m_timer.stop();
    m_blink.stop();
    m_running = false;
    m_window.reset();
    if (m_guide) {
        m_shell.stage().remove(m_guide);
        m_guide.reset();
    }
    m_leftHand.reset();
    m_rightHand.reset();
    m_pie.reset();
    for (const SpritePtr &s : std::as_const(m_countdown))
        m_shell.stage().remove(s);
    for (const SpritePtr &s : std::as_const(m_speed))
        m_shell.stage().remove(s);
    m_countdown.clear();
    m_speed.clear();
    if (m_colon) {
        m_shell.stage().remove(m_colon);
        m_colon.reset();
    }
}

void LessonRunner::hideSpeedCounter()
{
    for (const SpritePtr &s : std::as_const(m_speed))
        m_shell.stage().remove(s);
    m_speed.clear();
}

void LessonRunner::createHands(const LessonItem &item)
{
    if (!item.option(8))
        return;
    const int mode = item.rec.mode;
    m_keyboard = mode == 1 ? KeyMap::Keypad : (m_session.user().user.keyboardStyle ? KeyMap::Natural : KeyMap::Standard);
    Assets &a = m_shell.assets();
    auto make = [&](int id, const QPoint &pos) {
        const QByteArray data = a.data(QStringLiteral("anim.res"), id);
        auto h = std::make_unique<AnimSprite>(m_shell.stage(), data, pos, 15); // under the menu bar (z 20)
        h->setVisible(true);
        return h;
    };
    m_leftHand.reset();
    m_rightHand.reset();
    if (mode == 1) {
        m_rightHand = make(2506, QPoint(286, 329));
    } else if (m_keyboard == KeyMap::Natural) {
        m_leftHand = make(2507, QPoint(40, 310));
        m_rightHand = make(2508, QPoint(213, 310));
    } else {
        m_leftHand = make(2504, QPoint(109, 310));
        m_rightHand = make(2505, QPoint(230, 310));
    }
}

void LessonRunner::showRestHands(const LessonItem &item)
{
    createHands(item); // at rest: frame 0, no key highlighted (dictation waiting for the second Start)
}

void LessonRunner::begin(LessonItem &item, const Options &options)
{
    clear();
    m_item = &item;
    m_o = options;
    const SettingsInfo &s = m_session.user().settings;
    const int mode = item.rec.mode;
    m_keyboard = mode == 1 ? KeyMap::Keypad : (m_session.user().user.keyboardStyle ? KeyMap::Natural : KeyMap::Standard);
    m_speedGauge = s.s[5] != 0;
    m_tryAgain = false;
    m_pieCounter = 0;

    TypingSession::Config cfg;
    cfg.text = item.rec.text;
    cfg.mode = mode;
    cfg.stopOnError = item.flag(0);
    cfg.restartWord = item.flag(3);
    cfg.backspaceSetting = !item.option(9);
    cfg.placement = options.placement;
    cfg.intro = item.windowType == 0;
    cfg.errorLimit = options.errorLimit;

    const bool intro = item.windowType == 0;
    if (intro) {
        // The key-guide window: one key at a time.
        m_guide = std::make_shared<Sprite>();
        m_guide->image = QImage(options.windowRect.size(), QImage::Format_ARGB32_Premultiplied);
        m_guide->image.fill(Qt::white);
        m_guide->source = m_guide->image.rect();
        m_guide->pos = options.windowRect.topLeft();
        m_guide->z = 50;
        m_guide->opaque = true;
        m_shell.stage().add(m_guide);
    } else {
        TypingWindow::Options w;
        w.rect = options.windowRect;
        w.fontSlot = s.font ? 1 : 0;
        w.overstrike = s.display == 1;
        w.hiddenText = item.hiddenText;
        w.showCaret = !item.option(6);
        w.eolOn = item.option(10);
        m_window = std::make_unique<TypingWindow>(m_shell.stage(), w);
        // The lesson ends on its last character: trailing blanks of the generated text are dropped (LS1).
        QString lessonText = item.rec.text;
        while (lessonText.endsWith(QLatin1Char(' ')))
            lessonText.chop(1);
        cfg.text = m_window->setText(lessonText);
        item.rec.text = cfg.text;
    }
    m_typing.start(cfg);

    // Guide hands (spec 04 §6.3).
    createHands(item);
    if (options.pie && !intro && item.windowType >= 2) {
        const QByteArray data = m_shell.assets().data(QStringLiteral("anim.res"), 2492);
        m_pie = std::make_unique<AnimSprite>(m_shell.stage(), data, QPoint(574, 79), 40);
        m_pie->setVisible(false); // the slot stays empty until the pie first moves (round-6 LS2)
    }
    m_running = true;
    m_blink.start();
    if (options.speedTick && m_speedGauge)
        showSpeedCounter(0);
    m_cue = -1;
    if (!item.cues.isEmpty() && (item.flag(6) || item.dictationLetter > 0)) {
        m_cue = 0;
        playCue();
    }
    updateDisplay();
    updateHands();
    updateCountdown();
    m_timer.start();
}

void LessonRunner::drawDigits(QList<SpritePtr> &sprites, const QString &digits, const QPoint &origin, bool hideLeadingZeros)
{
    for (const SpritePtr &s : std::as_const(sprites))
        m_shell.stage().remove(s);
    sprites.clear();
    int x = origin.x();
    bool leading = hideLeadingZeros;
    for (int i = 0; i < digits.size(); ++i) {
        const QChar c = digits[i];
        if (!c.isDigit())
            continue;
        const int d = c.digitValue();
        if (leading && d == 0 && i + 1 < digits.size()) {
            x += 11;
            continue;
        }
        leading = false;
        const Bitmap bm = m_shell.assets().mavis(2494 + d);
        if (!bm.isNull()) {
            SpritePtr s = makeBitmapSprite(bm, m_shell.stage().palette());
            s->pos = QPoint(x, origin.y());
            s->z = 10;
            s->passThrough = true;
            m_shell.stage().add(s);
            sprites.append(s);
        }
        x += 11;
    }
}

void LessonRunner::showSpeedCounter(int value)
{
    const bool tenKey = m_item && m_item->rec.mode == 1;
    drawDigits(m_speed, QStringLiteral("%1").arg(qBound(0, value, 999), 3, 10, QLatin1Char('0')),
               tenKey ? QPoint(494, 345) : QPoint(25, 346), true);
}

void LessonRunner::updateCountdown()
{
    if (m_o.timeLimit <= 0) {
        return;
    }
    // Nothing is shown before the first key; then the display counts down every second, also while
    // the player is idle (round-6 LD13).
    if (!m_typing.started()) {
        for (const SpritePtr &s : std::as_const(m_countdown))
            m_shell.stage().remove(s);
        m_countdown.clear();
        if (m_colon)
            m_colon->visible = false;
        return;
    }
    if (m_colon)
        m_colon->visible = true;
    int remaining = m_o.timeLimit - int(m_typing.elapsedAt(m_shell.now()) / 1000);
    remaining = qMax(0, remaining);
    const int minutes = remaining / 60, seconds = remaining % 60;
    for (const SpritePtr &s : std::as_const(m_countdown))
        m_shell.stage().remove(s);
    m_countdown.clear();
    if (minutes > 60 || seconds > 60)
        return;
    const QPoint o(561, 167);
    auto digit = [&](int d, int x) {
        const Bitmap bm = m_shell.assets().mavis(2494 + d);
        if (bm.isNull())
            return;
        SpritePtr s = makeBitmapSprite(bm, m_shell.stage().palette());
        s->pos = QPoint(x, o.y());
        s->z = 10;
        s->passThrough = true;
        m_shell.stage().add(s);
        m_countdown.append(s);
    };
    if (minutes / 10 != 0)
        digit(minutes / 10, o.x());
    digit(minutes % 10, o.x() + 11);
    digit(seconds / 10, o.x() + 27);
    digit(seconds % 10, o.x() + 38);
    if (!m_colon) {
        const Bitmap bm = m_shell.assets().mavis(2642);
        if (!bm.isNull()) {
            m_colon = makeBitmapSprite(bm, m_shell.stage().palette());
            m_colon->pos = QPoint(o.x() + 22, o.y());
            m_colon->z = 10;
            m_colon->passThrough = true;
            m_shell.stage().add(m_colon);
        }
    }
}

void LessonRunner::updatePie()
{
    if (!m_pie)
        return;
    const int N = m_pie->frameCount();
    const int T = int(m_item->rec.text.size());
    if (N <= 0 || T <= 0)
        return;
    int target = N * m_typing.position() / T;
    if (target == N - 1 && m_typing.position() + 1 < T)
        target = N - 2;
    target = qBound(0, target, N - 1);
    const int cur = m_pie->frame();
    m_pie->setFrame(cur < target ? cur + 1 : cur > target ? cur - 1 : cur);
    if (m_pie->frame() > 0)
        m_pie->setVisible(true);
}

void LessonRunner::poseHandsAtStart()
{
    m_forcePose = true;
    updateHands();
    m_forcePose = false;
}

void LessonRunner::updateHands()
{
    if (!m_leftHand && !m_rightHand)
        return;
    const KeyMap &map = KeyMap::get(m_keyboard);
    // Hidden-text lessons keep the hands at rest until the first key (posing them would reveal the text).
    const bool rest = m_item && m_item->hiddenText && m_typing.keystrokes() == 0 && !m_forcePose;
    const QChar next = m_typing.expected();
    const int code = (next.isNull() || rest) ? 0 : next.unicode();
    // The table value is a 0-based frame index (0 = rest); one still frame per character
    // (spec 04 §6.3). An index past the end of the FLC counts as 0.
    auto show = [&](AnimSprite *h, int frame) {
        if (h)
            h->setFrame(frame >= 0 && frame < h->frameCount() ? frame : 0);
    };
    if (m_keyboard == KeyMap::Keypad) {
        show(m_rightHand.get(), map.rightFrame(code == '\r' ? 13 : code));
    } else {
        show(m_leftHand.get(), map.leftFrame(code));
        show(m_rightHand.get(), map.rightFrame(code));
    }
}

void LessonRunner::updateDisplay()
{
    if (m_window)
        m_window->update(m_typing.position(), m_typing.typedRow(), m_typing.pendingWrong());
    if (m_guide) {
        KeyGuideTexts t;
        t.list9005 = splitList(m_session.lessonObject(9005));
        t.str41258 = m_shell.str(41258);
        t.str15 = m_shell.str(15);
        t.str16 = m_shell.str(16);
        t.str59 = m_shell.str(59);
        t.str60 = m_shell.str(60);
        t.str61 = m_shell.str(61);
        t.str62 = m_shell.str(62);
        t.str41253 = m_shell.str(41253);
        t.str41254 = m_shell.str(41254);
        QChar key = m_typing.expected();
        if (m_item->rec.mode == 1 && key == QLatin1Char(' '))
            key = QLatin1Char('\r');
        if (!key.isNull()) {
            m_guide->image = renderKeyGuide(t, key, false, m_tryAgain, m_keyboard, m_guide->image.size(), 0);
            m_shell.stage().touch();
        }
    }
}

int LessonRunner::liveAdjustedSpeed() const
{
    return m_liveSpeed;
}

void LessonRunner::startClockNow()
{
    if (m_typing.started())
        return;
    m_typing.startClock(m_shell.now());
    m_timer.start();  // the one-second tick runs from the first key (spec 04 §6.6)
    updateCountdown(); // and the first value shows at once
}

void LessonRunner::updateLiveSpeed(qint64 t)
{
    // Spec 04 §9.1: computed on every key, before the key is judged, from the position (characters
    // advanced) and the errors so far; the counter shows it at its next one-second tick.
    const int mode = m_item ? m_item->rec.mode : 0;
    m_liveStats = {quint32(m_typing.position()), m_typing.elapsedAt(t), m_typing.keystrokes(), m_typing.errors()};
    const quint32 gross = typingSpeed(mode, quint32(m_typing.position()), m_typing.elapsedAt(t));
    m_liveSpeed = int(adjustedSpeed(gross, accuracyFraction(quint32(m_typing.position()), m_typing.errors())));
}

LessonResult LessonRunner::result(LessonResult::End end) const
{
    LessonResult r;
    r.end = end;
    r.keystrokes = m_typing.keystrokes();
    r.errors = m_typing.errors();
    r.chars = quint32(m_typing.position());
    r.elapsedMs = m_typing.elapsedMs();
    r.typed = m_typing.typed();
    r.intervals = m_typing.intervals();
    r.placement = m_o.placement;
    r.appMode = m_o.appMode;
    return r;
}

// After the lesson: the typing window goes away (the Mavis panel takes its place); the pie,
// the counters and the hands stay, the hands at rest after a completed lesson.
void LessonRunner::finishDisplay(bool resetHands, bool fullPie, bool keepWindow)
{
    m_timer.stop();
    m_blink.stop();
    m_running = false;
    if (!keepWindow)
        m_window.reset();
    if (m_guide && !keepWindow) {
        m_shell.stage().remove(m_guide);
        m_guide.reset();
    }
    if (fullPie && m_pie)
        m_pie->setFrame(m_pie->frameCount() - 1); // the full pie at the end
    if (resetHands) {
        if (m_leftHand)
            m_leftHand->setFrame(0);
        if (m_rightHand)
            m_rightHand->setFrame(0);
    }
    m_shell.stage().touch();
}

void LessonRunner::finish(LessonResult::End end)
{
    if (!m_running)
        return;
    m_running = false;
    m_timer.stop();
    const LessonResult r = result(end);
    if (onEnd)
        onEnd(r);
}

bool LessonRunner::keyPress(QKeyEvent *e)
{
    if (!m_running)
        return false;
    if (e->key() == Qt::Key_Escape)
        return false; // pause is handled by the screen
    if (e->modifiers() & (Qt::AltModifier | Qt::ControlModifier)) {
        if (e->key() != Qt::Key_Escape && !e->text().isEmpty() && e->text()[0] != QChar(0))
            startClockNow(); // Ctrl+R and friends start the clock too
        if ((e->modifiers() & Qt::ControlModifier) && e->key() == Qt::Key_R)
            playCue();
        return true; // other Alt and Ctrl combinations are ignored
    }
    ushort k = 0;
    if (e->key() == Qt::Key_Backspace)
        k = 8;
    else if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
        k = 13;
    else if (!e->text().isEmpty() && e->text()[0].isPrint())
        k = e->text()[0].unicode();
    else {
        if (e->key() == Qt::Key_Tab)
            startClockNow(); // Tab counts as a first keystroke, then is dropped
        return e->key() == Qt::Key_Tab;         // Tab is swallowed while typing
    }
    const qint64 t = m_shell.now();
    const bool intro = m_item->windowType == 0;
    // In an INTRO lesson a wrong key shows "Try again."
    if (!m_typing.started())
        startClockNow(); // the placement checkpoint hook reads the first-key time
    m_endAfterKey = false;
    if (onBeforeKey && onBeforeKey(m_typing))
        return true;
    updateLiveSpeed(t);
    const TypingSession::Outcome out = m_typing.key(k, t);
    if (!out.accepted)
        return true;
    if (out.error) {
        m_shell.playEffect(3577);
        m_tryAgain = intro;
    } else if (k != 8) {
        m_tryAgain = false;
    }
    updateDisplay();
    updateHands();
    updatePie();
    advanceCue();
    updateCountdown();
    if (onKey)
        onKey(m_typing);
    if (!m_running)
        return true;
    const bool endAfter = m_endAfterKey;
    m_endAfterKey = false;
    if (out.end == TypingSession::End::Completed || (endAfter && out.end == TypingSession::End::None))
        finish(LessonResult::End::Completed);
    else if (out.end == TypingSession::End::TooManyErrors)
        finish(LessonResult::End::TooManyErrors);
    return true;
}

void LessonRunner::playCue()
{
    if (!m_item || m_cue < 0 || m_cue >= m_item->cues.size())
        return;
    // Sound.res base id per dictation letter n (spec 04 §5.5); only the first cue's name selects it.
    static const int bases[10] = {3402, 3538, 3419, 3430, 3443, 3455, 3467, 3488, 3501, 3520};
    int letter = m_item->dictationLetter;
    if (letter < 1) {
        const QString name = m_item->cues.first().name; // DICTn.WAm
        const int at = name.indexOf(QStringLiteral("DICT"), 0, Qt::CaseInsensitive);
        if (at >= 0)
            letter = name.mid(at + 4).toInt();
    }
    if (letter < 1 || letter > 10)
        return;
    m_shell.playVoiceId(bases[letter - 1] + m_cue);
}

void LessonRunner::advanceCue()
{
    if (!m_item || m_item->cues.isEmpty())
        return;
    const int pos = m_typing.position();
    while (m_cue + 1 < m_item->cues.size() && pos >= m_item->cues[m_cue + 1].position) {
        ++m_cue;
        playCue();
    }
}

void LessonRunner::tick()
{
    if (!m_running)
        return;
    // The counter refreshes on the countdown's one-second tick, so only in timed lessons
    // (round-3 report: blank during an untimed lesson, the final value shown at its end).
    if (m_o.speedTick && m_speedGauge && m_typing.started())
        showSpeedCounter(liveAdjustedSpeed());
    if (m_o.timeLimit > 0 && m_typing.started()) {
        if (m_speedGauge && m_item->windowType >= 2 && !m_o.placement)
            showSpeedCounter(liveAdjustedSpeed());
        updateCountdown();
        if (m_typing.elapsedAt(m_shell.now()) / 1000 >= quint32(m_o.timeLimit))
            finish(LessonResult::End::TimeExpired);
    }
}

void LessonRunner::pause(int endButtonId, int stringId, std::function<void(int)> onChoice)
{
    pauseWithText(endButtonId, m_shell.str(stringId), std::move(onChoice));
}

void LessonRunner::pauseWithText(int endButtonId, const QString &text, std::function<void(int)> onChoice)
{
    if (!m_running)
        return;
    m_timer.stop();
    m_pauseStart = m_shell.now();
    if (m_window)
        m_window->setCaretOn(false);
    m_shell.showMessage(text, {1274, 1275, endButtonId}, [this, onChoice](int id) {
        if (id == 1274 || id == 2)
            resumeAfterPause(m_shell.now() - m_pauseStart);
        if (onChoice)
            onChoice(id == 2 ? 1274 : id);
    });
}

void LessonRunner::resumeAfterPause(qint64 pausedMs)
{
    m_typing.shiftTimes(pausedMs);
    if (m_running) {
        m_timer.start();
        updateCountdown(); // the reloaded value shows at once
    }
}

} // namespace qe
