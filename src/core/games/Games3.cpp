// SPDX-License-Identifier: GPL-3.0-or-later
#include "games/Game.h"
#include "games/GameKit.h"
#include "games/GlyphWord.h"

#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Text.h"

#include <cmath>

namespace qe {

using namespace gamekit;

namespace {

// ================================================================== Creature Lab
class CreatureLab : public GameBase
{
public:
    explicit CreatureLab(Shell &s) : GameBase(s, 10, QStringLiteral("mvCreLab.fsc")) { m_introVoice = 3259; }

protected:
    void configure(LessonItem &item) override
    {
        item.setFlag(0, true);
        item.setOption(9, true);
    }

    QByteArray lab(int id) { return assets().data(QStringLiteral("CreatLab.res"), id); }

    void setup() override
    {
        Shell &sh = shell();
        sh.setBackground(3155);
        playTheme(QStringLiteral("dnagame.wav"));
        // Words: CR and 0x1F removed, split on spaces, padded to a multiple of five.
        QString t = m_text;
        t.remove(QLatin1Char('\r')).remove(QChar(0x1F));
        m_queue = t.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (m_queue.isEmpty())
            m_queue << QStringLiteral("a");
        const QStringList source = m_queue;
        for (int i = 0; m_queue.size() % 5 != 0; ++i)
            m_queue << source[i % source.size()];
        m_perRound = int(m_queue.size()) / 5;
        // Time budget from the measured speed.
        const int g = qMax(1, int(session().user().user.mode[size_t(mode())].lessonGoal));
        int chars = 0;
        for (const QString &w : std::as_const(m_queue))
            chars += int(w.size());
        const int budget = mode() == 0 ? int(int((chars / 5.0) * 60 / g) * 1.75) : int(chars * 60 / g) * 2;
        // Hidden until its first step: the background's empty tube shows (spec 06p2 §5.2).
        m_gauge = add(lab(1100), GameObj::Kind::Single, 0, 100, QPoint(593, 45), false);
        m_gaugeStep = qMax(1, budget / 20); // truncated, not rounded
        m_budget = budget;
        // Creatures and their rows.
        static const int iconCreature[10] = {0, 6, 7, 8, 1, 5, 2, 3, 9, 4};
        QList<int> icons;
        for (int i = 0; i < 10; ++i)
            icons << i;
        for (int i = 0; i < 5; ++i)
            m_rowIcon[i] = icons.takeAt(randomInt(0, int(icons.size()) - 1));
        static const int rowColour[5] = {2, 1, 0, 4, 3};
        for (int r = 0; r < 5; ++r) {
            m_rowCreature[r] = iconCreature[m_rowIcon[r]];
            m_creatureColour[m_rowCreature[r]] = rowColour[r];
            static const int ys[5] = {255, 294, 333, 371, 410};
            GameObj *icon = add(lab(1705 + m_rowIcon[r]), GameObj::Kind::Plain, 5, 100, QPoint(570, ys[r]));
            icon->setFrame(0);
        }
        static const int roundY[5] = {194, 158, 123, 86, 45};
        for (int r = 0; r < 5; ++r) {
            m_swirl[r] = add(lab(1200 + r), GameObj::Kind::Single, 5, 100, QPoint(507, roundY[r]));
            m_capsule[r] = add(lab(1300 + r), GameObj::Kind::Single, 5, 100, QPoint(548, roundY[r]));
            m_swirl[r]->setFrame(0);
            m_capsule[r]->setFrame(0);
            m_capsule[r]->setVisible(r == 0); // a capsule appears when its round starts
        }
        m_capsule[0]->setFrame(1);
        m_strandBase = randomInt(0, 4);
        for (int k = 0; k < 5; ++k)
            spawnStrand(k);
        typing().setText(QStringLiteral(" "));
        m_target = QStringLiteral(" ");
    }

    bool onKeyBefore(ushort typed, QChar) override
    {
        if (typed == ' ' || typed == 8)
            return false;
        if (!m_timerStarted) {
            m_timerStarted = true;
            m_elapsed = 0;
        }
        if (m_selected < 0) {
            for (size_t i = 0; i < m_strands.size(); ++i) {
                Strand &s = m_strands[i];
                if (s.active && !s.word.isEmpty() && s.word[0].unicode() == typed) {
                    m_selected = int(i);
                    while (m_target.endsWith(QLatin1Char(' ')))
                        m_target.chop(1);
                    m_target += s.word;
                    m_lastWord = (m_taken + 1 >= m_queue.size() && m_completedTotal + 1 >= 5 * m_perRound);
                    m_target += m_lastWord ? QString() : QStringLiteral(" ");
                    typing().setText(m_target);
                    // Replacement strand of the same colour (except for the very last).
                    if (!m_lastWord)
                        spawnStrand(s.colourIndex, true);
                    m_typedInWord = 0;
                    return true;
                }
            }
            return false; // not the first letter of any strand: swallowed
        }
        return true;
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        Strand &s = m_strands[size_t(m_selected)];
        if (!correct) {
            effectId(QStringLiteral("CreatLab.res"), 1050);
            return;
        }
        ++m_typedInWord;
        if (s.glyphs)
            s.glyphs->setTyped(m_typedInWord);
        (void)typed;
        if (m_typedInWord >= int(s.word.size())) {
            const int creature = s.creature;
            ++m_votes[creature];
            ++m_roundDone;
            ++m_completedTotal;
            s.active = false;
            s.sprite.reset();
            s.glyphs.reset();
            m_selected = -1;
            if (m_roundDone >= m_perRound) {
                effectId(QStringLiteral("CreatLab.res"), 1052);
                finishRound();
            } else {
                effectId(QStringLiteral("CreatLab.res"), 1051);
                m_capsule[m_round]->setFrame(m_roundDone % 2 ? 2 : 1);
            }
        }
    }

    void onSecond() override
    {
        if (!m_timerStarted)
            return;
        ++m_elapsed;
        if (m_elapsed % m_gaugeStep == 0) {
            // Frame k first shows at t0 + (k + 1) x step; one step after frame 19 the time is out.
            if (m_gaugeNext > m_gauge->frameCount() - 1) {
                forceEnd(3);
                return;
            }
            m_gauge->setFrame(m_gaugeNext++);
            m_gauge->setVisible(true);
        }
    }

    void update(qint64 t) override
    {
        // Strands alternate frames after random delays.
        for (size_t i = 0; i < m_strands.size(); ++i) {
            Strand &s = m_strands[i];
            if (!s.active || !s.sprite || t < s.nextFlip)
                continue;
            s.flip = !s.flip;
            s.sprite->setFrame((int(i) == m_selected ? 2 : 0) + (s.flip ? 1 : 0));
            s.nextFlip = t + randomInt(150, 500);
        }
    }

    void runEnd(int outcome) override
    {
        shell().stopMusic();
        // All remaining strands and their words are gone while the end movies play and behind the
        // end box (round-5 report CL4).
        for (Strand &st : m_strands) {
            st.active = false;
            st.sprite.reset();
            st.glyphs.reset();
        }
        m_selected = -1;
        // The swirls and capsules go too, so the background's own art shows; the gauge stays frozen.
        for (int r = 0; r < 5; ++r) {
            if (m_swirl[r])
                m_swirl[r]->setVisible(false);
            if (m_capsule[r])
                m_capsule[r]->setVisible(false);
        }
        if (outcome == 3 || outcome == 4) {
            playOnce(QStringLiteral("Dnafail.wav"));
            GameObj *film = add(contentFlc(shell(), QStringLiteral("DNAfail.flc")), GameObj::Kind::OneShot, 200, 100, QPoint(0, 0));
            film->setHideWhenDone(true);
            film->restart();
            QTimer::singleShot((film->anim().frameCount() - 1) * film->anim().frameDelayMs() + 2000, this, [this, outcome]() {
                const QString text = outcome == 4 ? shell().str(7303) : shell().str(7300);
                resultText();
                showEndDialog(text);
            });
            return;
        }
        GameObj *film = add(contentFlc(shell(), QStringLiteral("DNASUCD.FLC")), GameObj::Kind::OneShot, 200, 100, QPoint(0, 0));
        film->setHideWhenDone(true);
        film->restart();
        const int wait = (film->anim().frameCount() - 1) * film->anim().frameDelayMs();
        QTimer::singleShot(wait, this, [this]() {
            // The 8 s run from the moment the assembled creature has finished playing (spec 06p2 §5.6).
            const int built = assemble();
            QTimer::singleShot(built + 8000, this, [this]() { showEndDialog(resultText()); });
        });
    }

private:
    struct Strand {
        bool active = false;
        QString word;
        int colourIndex = 0, creature = 0;
        std::unique_ptr<AnimSprite> sprite;
        std::unique_ptr<GlyphWord> glyphs;
        int slot = -1;
        bool flip = false;
        qint64 nextFlip = 0;
    };

    void spawnStrand(int k, bool replacement = false)
    {
        static const int slotPos[9][5] = {{171, 52, 171, 105, 132}, {70, 125, 50, 182, 168}, {238, 125, 218, 182, 168}, {39, 202, 39, 259, 132},
                                        {171, 202, 171, 259, 132}, {303, 202, 303, 259, 132}, {69, 279, 49, 336, 168}, {237, 279, 217, 336, 168},
                                        {171, 356, 171, 413, 132}};
        static const int strandColour[5] = {0, 1, 4, 3, 2};
        // The colour index k: the strand sprite 1700 + ((s + k) mod 5).
        const int sprite = 1700 + ((m_strandBase + k) % 5);
        const int colour = strandColour[sprite - 1700];
        // The next queued word whose first letter differs from every visible strand's.
        QString word;
        for (int tries = 0; tries < int(m_queue.size()) && word.isEmpty(); ++tries) {
            const int idx = (m_taken + tries) % int(m_queue.size());
            const QString &w = m_queue[idx];
            bool clash = false;
            for (const Strand &s : m_strands)
                clash |= s.active && !s.word.isEmpty() && s.word[0] == w[0];
            if (!clash) {
                word = w;
                m_queue.move(idx, m_taken % int(m_queue.size()));
            }
        }
        if (word.isEmpty())
            word = m_queue[m_taken % int(m_queue.size())];
        ++m_taken;
        int slot = randomInt(0, 8);
        for (int i = 0; i < 9; ++i, slot = (slot + 1) % 9) {
            bool used = false;
            for (const Strand &s : m_strands)
                used |= s.active && s.slot == slot;
            if (!used)
                break;
        }
        Strand s;
        s.active = true;
        s.word = word;
        s.colourIndex = k;
        s.slot = slot;
        // The creature whose row has this colour.
        s.creature = m_rowCreature[0];
        static const int rowColour[5] = {2, 1, 0, 4, 3};
        for (int r = 0; r < 5; ++r) {
            if (rowColour[r] == colour)
                s.creature = m_rowCreature[r];
        }
        s.sprite = std::make_unique<AnimSprite>(shell().stage(), lab(sprite), QPoint(slotPos[slot][0], slotPos[slot][1]), 180);
        s.sprite->setVisible(true);
        s.glyphs = std::make_unique<GlyphWord>(shell(), QStringLiteral("CreatLab.res"), 4000, word, QPoint(slotPos[slot][2], slotPos[slot][3]),
                                               slotPos[slot][4], word.size() > 9 ? 2 : 5, 181);
        // Reuse an inactive entry or append.
        for (Strand &e : m_strands) {
            if (!e.active) {
                e = std::move(s);
                return;
            }
        }
        m_strands.push_back(std::move(s));
        (void)replacement;
    }

    void finishRound()
    {
        // The creature with the most votes wins; ties go to the first in the fixed order.
        static const int order[10] = {0, 6, 7, 8, 1, 5, 2, 3, 9, 4};
        int best = -1, bestVotes = -1;
        for (int c : order) {
            if (m_votes[c] > bestVotes) {
                bestVotes = m_votes[c];
                best = c;
            }
        }
        m_winners[m_round] = best;
        const int colour = m_creatureColour[best];
        m_capsule[m_round]->setFrame(3 + colour);
        m_swirl[m_round]->setFrame(1 + colour);
        for (int &v : m_votes)
            v = 0;
        m_roundDone = 0;
        ++m_round;
        if (m_round < 5) {
            m_capsule[m_round]->setVisible(true);
            m_capsule[m_round]->setFrame(1);
        }
    }

    int assemble() // returns how long the creature takes to finish, in ms
    {
        static const int pos[10][9][2] = {
            {{234, 11}, {188, 232}, {-1, -1}, {94, 222}, {122, 201}, {188, 232}, {-1, -1}, {94, 222}, {23, 209}},
            {{245, 35}, {179, 251}, {-1, -1}, {84, 230}, {122, 201}, {179, 251}, {-1, -1}, {84, 230}, {22, 216}},
            {{243, 6}, {-1, -1}, {35, 25}, {129, 234}, {122, 201}, {-1, -1}, {35, 25}, {129, 234}, {86, 216}},
            {{252, 16}, {189, 233}, {-1, -1}, {100, 220}, {122, 201}, {189, 233}, {-1, -1}, {100, 220}, {46, 190}},
            {{210, 7}, {148, 223}, {-1, -1}, {130, 247}, {122, 201}, {148, 223}, {-1, -1}, {130, 247}, {82, 209}},
            {{268, 13}, {213, 217}, {-1, -1}, {99, 210}, {122, 201}, {213, 217}, {-1, -1}, {99, 210}, {30, 199}},
            {{239, 0}, {-1, -1}, {25, 1}, {156, 237}, {122, 201}, {-1, -1}, {25, 1}, {156, 237}, {56, 206}},
            {{291, 28}, {226, 236}, {-1, -1}, {169, 280}, {122, 201}, {226, 236}, {-1, -1}, {169, 280}, {77, 225}},
            {{233, 1}, {156, 195}, {-1, -1}, {126, 228}, {122, 201}, {156, 195}, {-1, -1}, {126, 228}, {56, 226}},
            {{232, 16}, {-1, -1}, {16, 23}, {159, 224}, {122, 201}, {-1, -1}, {16, 23}, {159, 224}, {68, 216}}};
        const int w[5] = {m_winners[0], m_winners[1], m_winners[2], m_winners[3], m_winners[4]};
        const int slotCreature[9] = {w[4], w[3], w[3], w[1], w[2], w[3], w[3], w[1], w[0]};
        bool pure = true;
        for (int i = 1; i < 9; ++i)
            pure &= slotCreature[i] == slotCreature[0];
        if (pure) {
            static const char *names[10] = {"zb", "tr", "pt", "rd", "lb", "ln", "fl", "fs", "cm", "bt"};
            GameObj *film = add(contentFlc(shell(), QStringLiteral("%1-all.flc").arg(QLatin1String(names[slotCreature[0]]))),
                                GameObj::Kind::OneShot, 150, 100, QPoint(0, 0));
            film->restart();
            effectId(QStringLiteral("CreatLab.res"), 3000 + 100 * slotCreature[0]);
            return (film->anim().frameCount() - 1) * film->anim().frameDelayMs();
        }
        int longest = 0;
        for (int i = 0; i < 9; ++i) {
            const int c = slotCreature[i];
            const int bodyC = w[2];
            const int px = pos[bodyC][i][0], py = pos[bodyC][i][1];
            if (px < 0)
                continue;
            const QByteArray flc = lab(2000 + 100 * c + i);
            if (flc.isEmpty())
                continue;
            GameObj *part = add(flc, GameObj::Kind::OneShot, 100 - i, 100, QPoint(px, py));
            part->restart();
            longest = qMax(longest, (part->anim().frameCount() - 1) * part->anim().frameDelayMs());
        }
        effectId(QStringLiteral("CreatLab.res"), 3001 + 100 * w[4]);
        return longest;
    }

    std::vector<Strand> m_strands;
    QStringList m_queue;
    QString m_target;
    int m_perRound = 1, m_taken = 0, m_round = 0, m_roundDone = 0, m_completedTotal = 0, m_selected = -1, m_typedInWord = 0;
    int m_strandBase = 0, m_budget = 0, m_gaugeStep = 1, m_elapsed = 0, m_gaugeNext = 0;
    int m_rowIcon[5] = {}, m_rowCreature[5] = {}, m_creatureColour[10] = {}, m_votes[10] = {}, m_winners[5] = {};
    bool m_timerStarted = false, m_lastWord = false;
    GameObj *m_gauge = nullptr, *m_swirl[5] = {}, *m_capsule[5] = {};
};

} // namespace

void registerGames3(Shell &shell)
{
    shell.registerFeature(QStringLiteral("Laboratory"), [](Shell &s) { return new CreatureLab(s); });
}

} // namespace qe
