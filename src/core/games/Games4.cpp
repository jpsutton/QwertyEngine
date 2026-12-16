// SPDX-License-Identifier: GPL-3.0-or-later
// Penguin Crossing (spec 06p2 §3).
#include "games/Game.h"
#include "games/GameKit.h"
#include "games/GlyphWord.h"

#include "session/Session.h"

#include <cmath>

namespace qe {

using namespace gamekit;

namespace {

class PenguinCrossing : public GameBase
{
public:
    explicit PenguinCrossing(Shell &s) : GameBase(s, 6, QStringLiteral("mvPeng.fsc")) { m_introVoice = 3265; }

protected:
    void configure(LessonItem &item) override
    {
        item.setFlag(0, true);   // must correct errors
        item.setOption(9, true); // no Backspace
    }

    // All spaces are removed from the text to type; the words are kept from the original.
    QString prepareText(const QString &text) override
    {
        const QString base = GameBase::prepareText(text);
        m_words = base.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (m_words.isEmpty())
            m_words << QStringLiteral("a");
        QString t = base;
        t.remove(QLatin1Char(' '));
        m_spaces = int(base.size() - t.size());
        m_chars = int(t.size());
        return t;
    }

    QByteArray pg(int id) { return assets().data(QStringLiteral("penguin.res"), id); }

    void setup() override
    {
        Shell &sh = shell();
        sh.setBackground(3153);
        playTheme(QStringLiteral("petheme.wav"));

        m_water = add(contentFlc(sh, QStringLiteral("Pg_twmv.flc")), GameObj::Kind::Loop, 1, 40, QPoint(0, 186));
        m_water->start();
        m_rock = add(pg(2398), GameObj::Kind::Loop, 2, 50, QPoint(0, 275));
        m_rock->start();
        // The idle penguin stays on frame 0 on the far shore until it jumps.
        setPenguin(2394, QPoint(470, 51), GameObj::Kind::OneShot, 350, 100);

        // Speed label ("WPM" / "KPM") and number.
        const QString label = sh.str(mode() == 1 ? 63 : 54);
        int x = 418;
        for (const QChar c : label) {
            auto g = std::make_unique<AnimSprite>(sh.stage(), pg(2200 + c.unicode()), QPoint(x, 389), 100);
            g->setVisible(true);
            x += g->size().width();
            m_label.push_back(std::move(g));
        }
        m_numberX = x + 10;
        showSpeed();

        // Difficulty (spec 06p2 §3.4).
        m_A = m_spaces + 1;
        m_C = m_chars + 1;
        const double gk = qMax(1, goal());
        m_speedWpm = mode() == 1 ? gk * m_A / m_C : gk;
        m_interval = m_speedWpm >= 51 ? 2000 : m_speedWpm >= 50 ? 2500 : 3000;
        m_target = m_speedWpm * 1.1;
        m_maxBergs = 3;
        m_k = mode() == 1 ? 220 : 170;
        updateVelocity();

        connect(&m_ambientTimer, &QTimer::timeout, this, &PenguinCrossing::ambient);
        m_ambientTimer.setSingleShot(true);
        ambient();
        // The spawn clock starts when the screen first appears; the first iceberg comes one interval later.
        m_spawnAt = now() + m_interval;
        m_spawnArmed = true;
    }

    // ------------------------------------------------------------- keys
    bool onKeyBefore(ushort typed, QChar) override
    {
        return typed != 8 && m_typingOn && m_cur >= 0 && !m_ending;
    }

    void onKeyAfter(ushort, bool correct) override
    {
        if (m_cur < 0)
            return;
        const int cur = m_cur;
        if (!correct) {
            if (m_riding)
                squawk(m_bergs[size_t(cur)]);
            return;
        }
        ++m_wordTyped;
        Berg &b = m_bergs[size_t(cur)];
        if (b.glyphs)
            b.glyphs->setTyped(m_wordTyped);
        const int len = int(m_words[b.word].size());
        if (m_wordTyped == len - 1)
            crouch();
        if (m_wordTyped >= len)
            wordDone(cur);
    }

    void onPaused(bool paused) override
    {
        // The spawn clock restarts with the current interval on resume.
        if (!paused && m_spawnArmed)
            m_spawnAt = now() + m_interval;
    }

    // ------------------------------------------------------------- per tick
    void update(qint64 t) override
    {
        if (m_spawnArmed && t >= m_spawnAt)
            spawnTick(t);

        // Icebergs: current damping, boarding, smash.
        for (size_t i = 0; i < m_bergs.size(); ++i) {
            Berg &b = m_bergs[i];
            if (!b.alive)
                continue;
            const double x = b.plate->x();
            if (x != b.lastX) {
                b.lastX = x;
                double vy = b.plate->vy();
                const double y = b.plate->y();
                if (x < 251 && y > 290)
                    vy *= 0.125;
                else if (x < 301 && y > 240)
                    vy *= 0.25;
                b.plate->setVelocity(b.plate->vx(), vy);
            }
            if (b.glyphs)
                b.glyphs->move(QPoint(int(b.plate->x()), int(b.plate->y())));
            if (b.word == 0 && !m_boarded && x <= 480 && !m_ending) {
                m_boarded = true;
                b.stopTarget = 50;
                m_cur = int(i);
                m_wordTyped = 0;
                jump(b, false);
            }
            if (x < 50)
                smash(int(i));
        }
        if (m_jumping)
            trackJump();
        else if (m_riding && m_cur >= 0 && m_bergs[size_t(m_cur)].alive)
            followBerg();
        if (m_squawk && m_squawk->visible() && !m_squawk->started()) {
            m_squawk->setVisible(false);
            if (m_peng)
                m_peng->setVisible(true);
        }
        if (m_crouching && m_peng && m_peng->frame() >= 3) {
            m_peng->setFrame(3);
            m_peng->stop();
            m_crouching = false;
            m_crouched = true;
        }
        if (m_smash && m_smash->visible() && !m_smash->started())
            m_smash->setVisible(false);
    }

    // ------------------------------------------------------------- end
    void runEnd(int outcome) override
    {
        m_ending = true;
        m_typingOn = false;
        m_spawnArmed = false;
        if (m_riding || m_jumping) {
            // The penguin dives into the water, for wins and losses alike.
            const QPoint p = m_peng ? m_peng->bounds().topLeft() : QPoint(470, 51);
            m_jumping = m_riding = false;
            m_crouching = m_crouched = false; // a pending crouch would freeze the dive on its 4th frame (PG5a)
            setPenguin(2396, p, GameObj::Kind::OneShot, 350, 100);
            m_peng->restart();
            effect(QStringLiteral("penguin.res"), QStringLiteral("PGPDIVE"));
            const int wait = (m_peng->anim().frameCount() - 1) * m_peng->anim().frameDelayMs();
            QTimer::singleShot(wait, this, [this]() { finale(); }); // no pause after the dive (spec 06p2 §3.9)
        } else {
            QTimer::singleShot(3000, this, [this]() { finale(); });
        }
        Q_UNUSED(outcome)
    }

private:
    struct Berg {
        GameObj *plate = nullptr;
        std::unique_ptr<GlyphWord> glyphs;
        int word = 0;
        int stopTarget = 50;
        double lastX = 1e9;
        bool alive = false;
        bool notified = false;
        int plateWidth = 0, plateHeight = 0;
    };

    // ---- helpers
    void setPenguin(int id, const QPoint &pos, GameObj::Kind kind, int z, int rate)
    {
        if (m_peng) {
            m_peng->stop();
            m_peng->setVisible(false);
        }
        m_peng = add(pg(id), kind, z, rate, pos, true);
        m_peng->setHideWhenDone(false);
        m_penguinIsShore = id == 2394;
    }

    void updateVelocity()
    {
        const double travel = m_k * m_maxBergs * m_C / (m_speedWpm * m_A);
        const double denom = qMax(1.0, travel - m_interval / 1000.0);
        m_v = 500.0 / denom;
        m_vx = -m_v;
        m_vy = 0.2 * m_v;
    }

    void ambient()
    {
        if (m_ending)
            return;
        effect(QStringLiteral("penguin.res"), QStringLiteral("PGPWATER"));
        const PcmClipPtr clip = assets().sound(QStringLiteral("penguin.res"), QStringLiteral("PGPWATER"));
        m_ambientTimer.start(clip ? int(qMax<qint64>(500, clip->durationMs())) : 4000);
    }

    void showSpeed()
    {
        m_number.clear();
        const int s = qBound(0, int(speed()), 999);
        int x = m_numberX;
        // Hundreds, tens, units: a digit below its place value is skipped and the slot advances 10 px;
        // a drawn digit advances by its glyph width (spec 06p2 §3.8). A speed of 0 shows nothing.
        static const int places[3] = {100, 10, 1};
        for (int i = 0; i < 3; ++i) {
            if (s < places[i]) {
                x += 10;
                continue;
            }
            const int digit = (s / places[i]) % 10;
            auto g = std::make_unique<AnimSprite>(shell().stage(), pg(2200 + '0' + digit), QPoint(x, 389), 100);
            g->setVisible(true);
            x += g->size().width();
            m_number.push_back(std::move(g));
        }
    }

    void showWord(Berg &b)
    {
        if (b.glyphs)
            return;
        b.glyphs = GlyphWord::forIceberg(shell(), QStringLiteral("penguin.res"), 2000, m_words[b.word], QPoint(int(b.plate->x()), int(b.plate->y())),
                                         b.plateWidth, int(b.plate->anim().sprite()->z) + 1);
    }

    // ---- spawning (spec 06p2 §3.5)
    void spawnTick(qint64 t)
    {
        showSpeed();
        const int adj = adjusted();
        const int T = int(m_target);
        if (adj > T) {
            if (m_interval > 1000)
                m_interval -= 500;
            if (m_maxBergs != 7)
                ++m_maxBergs;
            updateVelocity();
        } else if (adj < T && m_maxBergs > 3) {
            --m_maxBergs;
            updateVelocity();
        }
        m_spawnAt = t + m_interval;
        int live = 0;
        for (const Berg &b : m_bergs)
            live += b.alive ? 1 : 0;
        if (live < m_maxBergs && m_nextWord < m_words.size())
            spawnBerg(m_nextWord++);
    }

    int spawnBerg(int word)
    {
        const int type = randomInt(0, 4);
        const bool laneA = (m_laneA + m_laneB) % 2 == 0;
        int y = laneA ? 175 : 230;
        const int z = laneA ? 180 - 2 * m_laneB : 220 - 2 * m_laneA;
        (laneA ? m_laneA : m_laneB)++;
        double x = 550;
        // Spacing against the live iceberg of the previous word (spec 06p2 §3.5): only while it is
        // still at x > 450 (immediate spawns see it after its word-complete nudge).
        const int prev = word > 0 ? findBerg(word - 1) : -1;
        if (prev >= 0) {
            const double px = m_bergs[size_t(prev)].plate->x();
            if (550 - px < 100) {
                x = px + 100;
                int d = std::abs(int(m_vx * m_vy)); // product in floating point, truncated toward 0
                if (d == 0)
                    d = 1; // the original would divide by zero here
                y -= int((x - 550) / d);
            }
        }
        y = qMax(y, 165);
        Berg b;
        b.plate = add(pg(2389 + type), GameObj::Kind::Mover, z, 80, QPoint(int(x), y));
        b.plate->setPath(x, y, 280, 180, 6);
        b.plate->setVelocity(m_vx, m_vy);
        b.plate->start();
        b.plateWidth = b.plate->anim().size().width();
        b.plateHeight = b.plate->anim().size().height();
        b.word = word;
        b.stopTarget = word == 0 && !m_boarded ? 470 : 50;
        b.alive = true;
        m_bergs.push_back(std::move(b));
        m_lastSpawned = int(m_bergs.size()) - 1;
        m_spawnAt = now() + m_interval;
        return m_lastSpawned;
    }

    int findBerg(int word) const
    {
        for (size_t i = 0; i < m_bergs.size(); ++i)
            if (m_bergs[i].alive && m_bergs[i].word == word)
                return int(i);
        return -1;
    }

    // ---- the penguin (spec 06p2 §3.7)
    void crouch()
    {
        if (m_crouched || m_crouching || !m_riding)
            return;
        // Spec 06p2 §3.7: the crouch appears 16 px lower while the penguin is still the shore sprite
        // and 30 px higher after a squawk; the first crouch clears the "from shore" flag.
        const QPoint p = m_peng->bounds().topLeft() + QPoint(0, (m_penguinIsShore ? 16 : 0) - (m_squawked ? 30 : 0));
        m_squawked = false;
        m_fromShore = false;
        setPenguin(2395, p, GameObj::Kind::OneShot, 350, 100);
        m_peng->restart();
        m_crouching = true;
        m_rideOffset = p - QPoint(int(m_bergs[size_t(m_cur)].plate->x()), int(m_bergs[size_t(m_cur)].plate->y()));
    }

    void squawk(const Berg &b)
    {
        effect(QStringLiteral("penguin.res"), QStringLiteral("PGPSQUWK"));
        m_squawk = add(pg(2397), GameObj::Kind::OneShot, 351, 100, QPoint(int(b.plate->x()), int(b.plate->y()) - 110));
        m_squawk->setHideWhenDone(true);
        m_squawk->restart();
        m_squawked = true;
    }

    void jump(const Berg &target, bool fromBerg)
    {
        Q_UNUSED(target)
        effect(QStringLiteral("penguin.res"), QStringLiteral("PGPJUMP"));
        const QPoint p = m_peng->bounds().topLeft();
        if (!fromBerg) {
            // The first boarding: the shore sprite itself plays the leap from frame 0 (it is moved by
            // the jump tracking) and the "from shore" flag is set.
            m_peng->restart();
            m_fromShore = true;
        } else if (m_crouched && m_peng && m_peng->frame() >= 3) {
            // continue from the crouch pose
            m_peng->start();
        } else {
            setPenguin(2395, p, GameObj::Kind::OneShot, 350, 100);
            m_peng->restart();
        }
        m_crouched = m_crouching = false;
        m_jumpPos = QPointF(p);
        m_jumping = true;
        m_riding = false;
        m_typingOn = false;
        m_landed = false;
    }

    void trackJump()
    {
        if (m_cur < 0 || !m_peng) {
            m_jumping = false;
            return;
        }
        Berg &b = m_bergs[size_t(m_cur)];
        const int n = m_peng->frameCount();
        const int frame = m_peng->frame();
        double f = n > 0 ? double(frame) / n : 0;
        if (f == 0)
            f = qAbs(int(b.plate->vx()) / 100) + 0.15;
        const double bx = b.plate->x(), by = b.plate->y();
        double dy = by - m_jumpPos.y() - 145;
        if (m_fromShore && n - frame <= 10)
            dy -= 16;
        m_jumpPos.rx() += int((bx - m_jumpPos.x()) * f);
        m_jumpPos.ry() += int(dy * f);
        m_peng->setPos(m_jumpPos.x(), m_jumpPos.y());
        const int remaining = n - 1 - frame;
        if (remaining <= 3 && !m_landed) {
            m_landed = true;
            showWord(b);
            m_typingOn = true;
        }
        if (remaining <= 1 || !m_peng->started()) {
            m_jumping = false;
            m_riding = true;
            if (m_jumpNoted) {
                typing().shiftTimes(now() - m_jumpNoted);
                m_jumpNoted = 0;
            }
            m_rideOffset = QPoint(int(m_jumpPos.x() - bx), int(m_jumpPos.y() - by));
            m_peng->setFrame(n - 1);
            m_peng->stop();
            m_wordTyped = 0;
            showWord(b);
            m_typingOn = !m_ending;
        }
    }

    void followBerg()
    {
        const Berg &b = m_bergs[size_t(m_cur)];
        if (m_peng)
            m_peng->setPos(b.plate->x() + m_rideOffset.x(), b.plate->y() + m_rideOffset.y());
    }

    void wordDone(int bergIndex)
    {
        Berg &done = m_bergs[size_t(bergIndex)];
        // The completed iceberg is nudged 50 px left and 50 div |trunc(vx)| px down.
        const int vx = qMax(1, int(std::abs(done.plate->vx())));
        done.plate->setPos(done.plate->x() - 50, done.plate->y() + 50 / vx);
        // The finished word stays drawn on its iceberg in the typed colour (round-6 PG4).
        m_jumpNoted = now(); // the jump that follows does not count for the speed (spec 04 §9.1)
        m_typingOn = false;
        showSpeed();
        const int next = m_bergs[size_t(bergIndex)].word + 1;
        if (next >= m_words.size()) {
            // Last word: the run ends through the base game's end-of-text handling.
            m_spawnArmed = false;
            return;
        }
        int idx = findBerg(next);
        if (idx < 0) {
            idx = spawnBerg(next);
            if (m_nextWord <= next)
                m_nextWord = next + 1;
        }
        m_cur = idx;
        m_wordTyped = 0;
        m_riding = false;
        jump(m_bergs[size_t(idx)], true);
    }

    void smash(int i)
    {
        Berg &b = m_bergs[size_t(i)];
        b.alive = false;
        b.plate->stop();
        b.plate->setVisible(false);
        b.glyphs.reset();
        if (!m_smash || !m_smash->visible()) {
            m_smash = add(pg(2351 + randomInt(0, 2)), GameObj::Kind::OneShot, 1, 25, QPoint(0, 275));
            m_smash->setHideWhenDone(true);
            m_smash->restart();
            effectId(QStringLiteral("penguin.res"), 3379);
        }
        if (m_cur == i && (m_riding || m_jumping) && !m_ending) {
            m_crashed = true;
            forceEnd(5);
        }
    }

    void finale()
    {
        m_water->stop();
        for (Berg &b : m_bergs)
            if (b.plate)
                b.plate->stop();
        shell().stopMusic();
        if (m_peng)
            m_peng->setVisible(false);
        const int out = outcome();
        const bool lose = out == 4 || m_crashed;
        GameObj *film;
        if (lose) {
            playOnce(QStringLiteral("pelose.wav"));
            film = add(contentFlc(shell(), QStringLiteral("pgFail.flc")), GameObj::Kind::OneShot, 400, 100, QPoint(0, 64));
        } else {
            playOnce(QStringLiteral("pewin.wav"));
            film = add(contentFlc(shell(), QStringLiteral("pgsucd.flc")), GameObj::Kind::OneShot, 400, 100, QPoint(0, 0));
        }
        film->restart();
        // A one-shot is finished when its last real frame appears: the box opens at once (spec 06p2 §3.9).
        const int wait = (film->anim().frameCount() - 1) * film->anim().frameDelayMs();
        QTimer::singleShot(wait, this, [this, out]() {
            const QString standard = resultText();
            const QString text = out == 4 ? shell().str(7303) : m_crashed ? shell().str(67) : standard;
            showEndDialog(text);
        });
    }

    // data
    QStringList m_words;
    int m_spaces = 0, m_chars = 0;
    GameObj *m_water = nullptr, *m_rock = nullptr, *m_peng = nullptr, *m_squawk = nullptr, *m_smash = nullptr;
    std::vector<std::unique_ptr<AnimSprite>> m_label, m_number;
    int m_numberX = 0;
    QTimer m_ambientTimer;

    double m_A = 1, m_C = 1, m_speedWpm = 40, m_target = 44, m_k = 170, m_v = 5, m_vx = -5, m_vy = 1;
    int m_interval = 3000, m_maxBergs = 3;
    qint64 m_spawnAt = 0;
    bool m_spawnArmed = false;

    std::vector<Berg> m_bergs;
    int m_nextWord = 0, m_lastSpawned = -1, m_cur = -1, m_laneA = 0, m_laneB = 0;
    int m_wordTyped = 0;
    bool m_boarded = false, m_typingOn = false, m_riding = false, m_jumping = false, m_landed = false, m_fromShore = false, m_penguinIsShore = true;
    qint64 m_jumpNoted = 0;
    bool m_crouching = false, m_crouched = false, m_squawked = false;
    bool m_crashed = false, m_ending = false;
    QPointF m_jumpPos;
    QPoint m_rideOffset;
};

} // namespace

void registerGames4(Shell &shell)
{
    shell.registerFeature(QStringLiteral("Penguin"), [](Shell &s) { return new PenguinCrossing(s); });
}

} // namespace qe
