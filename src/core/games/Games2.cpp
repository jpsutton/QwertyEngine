// SPDX-License-Identifier: GPL-3.0-or-later
#include "games/Game.h"
#include "games/GameKit.h"

#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Text.h"

namespace qe {

using namespace gamekit;

namespace {

// ================================================================ Check-Out Time
class CheckOutTime : public GameBase
{
public:
    explicit CheckOutTime(Shell &s) : GameBase(s, 8, QStringLiteral("mvGroc.fsc")) { m_introVoice = 3261; }

    void start() override
    {
        // 10-key mode is forced while the game runs (spec 06p1 §4.1).
        // The ordinary typing-mode switch: set the mode and re-initialise the course without resetting it,
        // remembering placementPending (spec 06p1 §4.1); chapter/sub of either mode stay as they are.
        Session &se = *shell().session();
        m_savedMode = se.user().settings.typingMode;
        m_savedPlacement = se.course().placementPending();
        se.user().settings.typingMode = 1;
        se.course().initialise();
        GameBase::start();
    }

    void shutdown() override
    {
        Session &se = *shell().session();
        se.user().settings.typingMode = m_savedMode;
        se.course().initialise();
        se.course().setPlacementPending(m_savedPlacement);
        delete m_box;
        m_box = nullptr;
        GameBase::shutdown();
    }

protected:
    QString prepareText(const QString &text) override { return GameBase::prepareText(text) + QLatin1Char(' '); }

    void configure(LessonItem &item) override { item.setOption(9, true); }

    void setup() override
    {
        Shell &sh = shell();
        sh.setBackground(3148);
        playTheme(QStringLiteral("GRTHEME.WAV"));
        const int p1 = session().user().user.mode[1].lessonGoal;
        static const int table[9][5] = {{100, 50, 100, 120, 5}, {130, 70, 110, 140, 5}, {160, 80, 120, 150, 4}, {190, 90, 130, 160, 4},
                                        {230, 140, 140, 150, 4}, {250, 150, 150, 160, 3}, {280, 160, 160, 170, 3}, {310, 170, 170, 180, 2},
                                        {100000, 180, 180, 190, 2}};
        int row = 0;
        while (row < 8 && p1 >= table[row][0])
            ++row;
        m_scannerRate = table[row][2];
        m_itemRate = table[row][3];
        m_seconds = table[row][4];
        GameObj *belt = add(anim(2411), GameObj::Kind::Loop, 0, table[row][1], QPoint(29, 183));
        belt->setLoop(true);
        belt->start();
        m_flash = add(anim(2430), GameObj::Kind::OneShot, 0, m_scannerRate, QPoint(341, 222), false);
        m_flash->setHideWhenDone(true);
        const QColor c[5] = {QColor(240, 240, 240), QColor(240, 240, 240), QColor(240, 255, 240), QColor(255, 128, 0), QColor(0, 0, 0)};
        m_box = new SingleLineWindow(sh.stage(), QRect(475, 335, 100, 40), c, false);
        m_box->setOneWord(true);
        m_box->setVisible(false);
        m_words = m_text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        spawn();
    }

    bool onKeyBefore(ushort typed, QChar expected) override
    {
        m_expBefore = expected;
        return m_open && typed != 8;
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        if (typed == 8)
            return;
        if (!correct)
            m_wordErrors = true;
        drawBox();
        // The price is finished by the keystroke typed where the separator was expected (spec 06p1 §4.2
        // step 5), or when the text ends.
        const QChar next = typing().expected();
        if (next.isNull() || (m_expBefore == QLatin1Char(' ') && next != QLatin1Char(' ')))
            finishWord();
    }

    void onSecond() override
    {
        // The price countdown runs only once the first key has been typed (the first price box stays
        // open until then; round-4 report CO2).
        // With the Timer setting Off the loaded limit is 0, the timer never ticks and prices never
        // time out (spec 06p1 §4.2).
        if (!m_open || typing().keystrokes() == 0 || !item().option(4))
            return;
        if (--m_left <= 0) {
            // Time ran out: the rest of the word counts as wrong characters.
            m_wordErrors = true;
            while (!typing().expected().isNull() && typing().expected() != QLatin1Char(' ')) {
                const auto out = typing().key(ushort(typing().expected() == QLatin1Char('0') ? '1' : '0'), now());
                if (out.end == TypingSession::End::TooManyErrors) {
                    forceEnd(4);
                    return;
                }
            }
            if (typing().expected() == QLatin1Char(' ')) {
                // The separator is typed too, as the original does when the time runs out.
                const auto out = typing().key(' ', now());
                if (out.end == TypingSession::End::TooManyErrors) {
                    forceEnd(4);
                    return;
                }
            }
            finishWord();
        }
    }

    void update(qint64 t) override
    {
        // The price box's caret blinks at the system caret rate (round-5 report CO1b).
        if (m_box && t - m_caretToggle >= 530) {
            m_caretToggle = t;
            m_caretState = !m_caretState;
            m_box->setCaretOn(m_caretState);
        }
        // The bagged item leaves the screen while the next one is already on its way.
        if (m_bag && m_bag->x() <= 48) {
            m_bag->setVisible(false);
            m_bag->stop();
            m_bag = nullptr;
        }
        if (!m_item || m_ending)
            return;
        // Arrival at the scanner.
        if (m_state == State::Travelling && m_item->visible() && m_item->x() <= m_scanX) {
            m_item->stop();
            m_state = State::Scanning;
            m_flash->setVisible(true);
            m_flash->restart();
            effect(QStringLiteral("grocery.res"), QStringLiteral("FOODSCAN"));
        }
        if (m_state == State::Scanning && !m_flash->visible()) {
            m_state = State::Typing;
            if (m_gapStart) {
                typing().shiftTimes(now() - m_gapStart);
                m_gapStart = 0;
            }
            m_open = true;
            m_left = m_seconds;
            m_wordErrors = false;
            m_box->setVisible(true);
            drawBox();
        }
    }

    void runEnd(int outcome) override
    {
        m_ending = true;
        m_open = false;
        m_box->setVisible(false);
        shell().stopMusic();
        const bool lose = outcome == 4;
        playOnce(lose ? QStringLiteral("GrLose.wav") : QStringLiteral("GrWin.wav"));
        // The modal result movie, then the end dialog.
        auto endDialog = [this, outcome]() {
            const QString text = outcome == 4 ? shell().str(7303) : QString();
            const QString result = resultText();
            showEndDialog(text.isEmpty() ? result : text);
        };
        const QString movie = shell().install().contentFile(lose ? QStringLiteral("grocfail.smk") : QStringLiteral("grocrwrd.smk"));
        if (!shell().playMovie(movie, QPoint(0, 0), false, endDialog, true))
            QTimer::singleShot(1500, this, endDialog);
    }

private:
    enum class State { Idle, Travelling, Scanning, Typing, Bagging };

    void spawn()
    {
        static const int items[16][6] = {{2407, 2408, 223, 380, 193, 222}, {2409, 2410, 213, 380, 143, 215}, {2412, 2413, 211, 320, 64, 211},
                                         {2437, 2438, 165, 330, 140, 165}, {2414, 2415, 188, 320, 89, 199}, {2441, 2442, 158, 330, 108, 159},
                                         {2443, 2444, 207, 360, 147, 214}, {2422, 2423, 214, 320, 117, 214}, {2445, 2446, 155, 380, 153, 155},
                                         {2447, 2448, 138, 380, 135, 137}, {2426, 2427, 191, 330, 107, 191}, {2428, 2429, 212, 350, 119, 213},
                                         {2449, 2450, 155, 370, 161, 155}, {2431, 2432, 187, 360, 142, 189}, {2433, 2434, 213, 370, 131, 213},
                                         {2435, 2436, 185, 350, 116, 185}};
        int k;
        do {
            k = randomInt(0, 15);
        } while (k == m_last);
        m_last = k;
        const auto &it = items[k];
        m_scanX = it[3];
        m_splatId = it[1];
        m_splatPos = QPoint(it[4], it[5]);
        auto o = std::make_unique<GameObj>(shell(), anim(it[0]), GameObj::Kind::Mover, 2, m_itemRate);
        o->setVelocity(-6, 0);
        o->setPath(600, it[2], it[3], it[2], 6);
        o->setVisible(true);
        o->start();
        m_item = o.get();
        m_y = it[2];
        m_objects.push_back(std::move(o));
        m_state = State::Travelling;
    }

    void nextItem()
    {
        if (typing().expected().isNull()) {
            m_state = State::Idle;
            return;
        }
        spawn();
    }

    QString currentWord()
    {
        const QString &t = m_text;
        int start = typing().position();
        while (start > 0 && t[start - 1] != QLatin1Char(' '))
            --start;
        int end = start;
        while (end < t.size() && t[end] != QLatin1Char(' '))
            ++end;
        return t.mid(start, end - start);
    }

    void drawBox()
    {
        const QString word = currentWord();
        int start = typing().position();
        while (start > 0 && m_text[start - 1] != QLatin1Char(' '))
            --start;
        const QString typed = typing().typedRow().mid(start);
        m_box->update(word, typed, false, true);
    }

    void finishWord()
    {
        m_open = false;
        m_box->setVisible(false);
        m_gapStart = now(); // the gap until the next price box does not count for the speed (spec 04 §9.1)
        if (!m_wordErrors) {
            m_item->setVelocity(-10, 0.5);
            m_item->setPath(m_item->x(), m_item->y(), 48, m_y + 65, 6);
            m_item->setRate(m_itemRate + 60);
            m_item->start();
            effect(QStringLiteral("grocery.res"), QStringLiteral("PAPERBAG"));
            // The next item is spawned right after every finished word (spec 06p1 §4.2 step 1).
            m_bag = m_item;
            m_item = nullptr;
            m_state = State::Idle;
            nextItem();
        } else {
            GameObj *splat = add(anim(m_splatId), GameObj::Kind::OneShot, 2, 100, m_splatPos);
            splat->setHideWhenDone(true);
            splat->restart();
            m_item->setVisible(false);
            m_item->stop();
            effect(QStringLiteral("grocery.res"), QStringLiteral("FOODSPLT"));
            m_state = State::Idle;
            nextItem();
        }
        if (typing().expected().isNull() && typing().position() >= m_text.size())
            forceEnd(5);
    }

    QChar m_expBefore;
    qint64 m_caretToggle = 0, m_gapStart = 0;
    bool m_caretState = true;
    bool m_savedPlacement = false;
    int m_savedMode = 0, m_scannerRate = 100, m_itemRate = 120, m_seconds = 5, m_last = -1, m_scanX = 380, m_left = 0, m_y = 200;
    int m_splatId = 0;
    QPoint m_splatPos;
    bool m_open = false, m_wordErrors = false, m_ending = false;
    State m_state = State::Idle;
    GameObj *m_item = nullptr, *m_bag = nullptr, *m_flash = nullptr;
    SingleLineWindow *m_box = nullptr;
    QStringList m_words;
};

} // namespace

void registerGames2(Shell &shell)
{
    shell.registerFeature(QStringLiteral("Grocery"), [](Shell &s) { return new CheckOutTime(s); });
}

} // namespace qe
