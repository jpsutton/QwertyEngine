// SPDX-License-Identifier: GPL-3.0-or-later
#include "games/Game.h"
#include "games/GameKit.h"

#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Text.h"

namespace qe {

using namespace gamekit;

namespace {

const QColor kBlack(0, 0, 0);
constexpr int kRestX = 264; // where the bug parade rests after its walk-in

// =============================================================== Chameleon Picnic
class Chameleon : public GameBase
{
public:
    explicit Chameleon(Shell &s) : GameBase(s, 4, QStringLiteral("mvCham.fsc")) { m_introVoice = 3260; }

protected:
    void configure(LessonItem &item) override { item.setFlag(0, true); }

    void setup() override
    {
        Shell &sh = shell();
        const int r = randomInt(0, 8);
        sh.setBackground(r < 3 ? 3130 : r < 6 ? 3131 : 3132);
        playTheme(QStringLiteral("CHTHEME.WAV"));
        const bool setA = randomInt(0, 9) < 5;
        m_parade = add(anim(setA ? 2356 : 2357), GameObj::Kind::Loop, 10, 200, QPoint(600, 348));
        m_parade->setLoop(true);
        m_parade->start();
        m_tongue = add(anim(setA ? 2386 : 2387), GameObj::Kind::OneShot, 0, 100, QPoint(300, 155), false);
        m_jump = add(anim(setA ? 2354 : 2355), GameObj::Kind::OneShot, 10, 30, QPoint(179, 310), false);
        m_jump->setHideWhenDone(true);
        GameObj *eye = add(anim(2388), GameObj::Kind::Loop, 0, 2, QPoint(411, 148));
        eye->start();
        m_sheet = sh.assets().mavis(3200);
        m_placards = std::make_shared<Sprite>();
        m_placards->z = 100;
        m_placards->passThrough = true;
        sh.stage().add(m_placards);
        m_walkSteps = 8;
        m_walkTimer.setInterval(50);
        connect(&m_walkTimer, &QTimer::timeout, this, [this]() { walk(); });
        m_walkTimer.start();
        drawPlacards();
    }

    void shutdown() override
    {
        m_walkTimer.stop();
        if (m_placards)
            shell().stage().remove(m_placards);
        GameBase::shutdown();
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        if (typed == 8)
            return;
        if (correct) {
            effect(QStringLiteral("chaml.res"), QStringLiteral("BUGZAP"));
            m_tongue->setVisible(true);
            m_tongue->restart();
            // The hop is relative to the parade's rest position, so fast typing never makes it drift:
            // jump +36, step back at once, then three more steps (spec 06p1 §3.2, round-4 CH1).
            if (m_walkSteps <= 0) {
                m_parade->setPos(kRestX + 36 - 9, m_parade->y());
                m_hops = 3;
            }
            // The placards are refreshed at the tongue's middle frame, not at the key (spec 06p1 §3.2/§3.4).
            const int half = qMax(1, m_tongue->anim().frameCount() / 2) * m_tongue->anim().frameDelayMs();
            QTimer::singleShot(half, this, [this]() {
                m_placardPos = typing().position();
                drawPlacards();
            });
        } else {
            effect(QStringLiteral("chaml.res"), QStringLiteral("BUGJMP"));
            m_jump->setVisible(true);
            m_jump->restart();
        }
    }

    void update(qint64) override
    {
        if (m_tongue && m_tongue->visible() && !m_tongue->started())
            m_tongue->setVisible(false);
        if (m_winWait == 1 && m_lastFlower && m_lastFlower->frame() >= m_lastFlower->frameCount() - 1) {
            // A busy wait in the original: nothing on screen changes and no input is processed for 2 s
            // (spec 06p1 §3.4); the sound already playing continues.
            m_winWait = 2;
            for (auto &o : m_objects)
                o->pause();
            QTimer::singleShot(2000, this, [this]() {
                shell().stopAllSounds(0);
                showEndDialog(resultText());
            });
        }
    }

    void runEnd(int outcome) override
    {
        m_walkTimer.stop();
        if (outcome == 4 || outcome == 3) {
            // Spec 06p1 §3.4: the box opens in the same step and the stage is not redrawn, so the
            // frozen bug parade and its placards stay visible behind it.
            m_jump->stop();
            const QString lost = resultText(); // once: every call records the run again
            showEndDialog(lost.isEmpty() ? shell().str(7303) : lost);
            return;
        }
        // Completed: the bug is hidden at once; the placards go empty at the tongue's middle frame
        // (the refresh scheduled by the last correct key).
        m_parade->setVisible(false);
        static const int ids[24] = {2366, 2363, 2364, 2363, 2366, 2363, 2368, 2369, 2368, 2369, 2368, 2369,
                                    2374, 2375, 2374, 2375, 2378, 2379, 2382, 2383, 2382, 2383, 2382, 2383};
        static const int xs[24] = {15, 56, 15, 57, 15, 57, 124, 187, 124, 187, 117, 182, 5, 57, 4, 57, 4, 56, 111, 150, 110, 148, 111, 148};
        static const int ys[24] = {172, 169, 130, 128, 87, 87, 159, 158, 113, 110, 60, 67, 350, 349, 317, 314, 286, 281, 371, 372, 336, 343, 301, 310};
        for (int i = 0; i < 24; ++i) {
            GameObj *o = add(anim(ids[i]), GameObj::Kind::OneShot, 0, 10, QPoint(xs[i], ys[i]));
            o->restart();
        }
        static const int flowers[4][3] = {{2358, 12, 25}, {2359, 153, 0}, {2360, 3, 212}, {2361, 141, 237}};
        for (const auto &f : flowers) {
            GameObj *o = add(anim(f[0]), GameObj::Kind::OneShot, 0, 10, QPoint(f[1], f[2]));
            o->restart();
            m_lastFlower = o;
        }
        playOnce(QStringLiteral("CHWIN.WAV"));
        m_winWait = 1; // the 2 s wait starts when the last flower reaches its last frame (update())
    }

private:
    void walk()
    {
        if (m_walkSteps > 0) {
            // The walk-in takes a step every 100 ms; the timer runs at 50 ms for the hop.
            if ((m_walkTick++ & 1) == 0) {
                m_parade->setPos(m_parade->x() - 42, m_parade->y());
                --m_walkSteps;
            }
        } else if (m_hops > 0 && m_parade->x() > kRestX) {
            m_parade->setPos(qMax(double(kRestX), m_parade->x() - 9), m_parade->y());
            --m_hops;
        }
        drawPlacards();
    }

    void drawPlacards()
    {
        QImage img(9 * 38, 23, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        if (!m_sheet.isNull()) {
            const SpritePtr sheet = makeBitmapSprite(m_sheet, shell().stage().palette(), false);
            QPainter p(&img);
            const QString rest = m_text.mid(m_placardPos, 9);
            for (int i = 0; i < rest.size(); ++i) {
                const int idx = qBound(0, rest[i].unicode() - 32, 95);
                p.drawImage(i * 38, 0, sheet->image, (idx % 16) * 21, (idx / 16) * 23, 21, 23);
            }
        }
        m_placards->image = img;
        m_placards->source = img.rect();
        m_placards->pos = QPoint(int(m_parade->x()) + 60, 350);
        shell().stage().touch();
    }

    GameObj *m_parade = nullptr, *m_tongue = nullptr, *m_jump = nullptr;
    SpritePtr m_placards;
    Bitmap m_sheet;
    QTimer m_walkTimer;
    int m_walkSteps = 0, m_hops = 0, m_walkTick = 0, m_placardPos = 0, m_winWait = 0;
    GameObj *m_lastFlower = nullptr;
};

// ===================================================================== Road Race
class RoadRace : public GameBase
{
public:
    explicit RoadRace(Shell &s) : GameBase(s, 6, QStringLiteral("mvRace.fsc")) { m_introVoice = 3263; }

protected:
    void setup() override
    {
        Shell &sh = shell();
        const int r = randomInt(0, 8);
        m_bg = r < 3 ? 3103 : r < 6 ? 3101 : 3102;
        sh.setBackground(m_bg);
        playTheme(QStringLiteral("RATHEME.WAV"));
        if (mode() == 1)
            bitmapSprite(sh, 3104, QPoint(42, 432));
        m_gk = goal() > 0 ? goal() : 40;
        const int R = m_gk + 60;
        const QColor c[5] = {QColor(255, 198, 8), QColor(78, 117, 197), QColor(91, 163, 52), QColor(255, 0, 0), QColor(0, 0, 0)};
        m_line = new SingleLineWindow(sh.stage(), QRect(150, 290, 300, 63), c, session().user().settings.display == 1);
        m_pace = add(anim(2458), GameObj::Kind::Pace, 10, 100, QPoint(293, 42));
        m_scenery = {add(anim(2455), GameObj::Kind::Loop, 4, R, QPoint(17, 174)), add(anim(2456), GameObj::Kind::Loop, 3, R, QPoint(529, 54))};
        m_sign = add(anim(2459), GameObj::Kind::Loop, 4, R, QPoint(309, 114), false);
        m_sign->setRestartDelay(15000);
        m_accuracy = add(anim(2451), GameObj::Kind::Gauge, 0, 100, QPoint(505, 349), false);
        m_speedGauge = add(anim(2457), GameObj::Kind::Gauge, 0, 100, QPoint(25, 351), false); // drawn from the first key
        static const int splatIds[3] = {2452, 2453, 2454};
        m_splats = std::make_unique<Splats>(sh, m_objects, std::vector<int>(splatIds, splatIds + 3), 24, QRect(20, 20, 530, 210), 20, 1, 100);
        m_timed = item().option(4);
        if (m_timed) {
            const int limit = item().rec.timeLimit ? item().rec.timeLimit : gameTimeLimit(int(m_text.size()), mode(), m_gk);
            startTimer(limit);
            showCountdown(QPoint(278, 420), 0xCE, 0xEB);
        }
        refresh();
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        if (typed == 8)
            return;
        if (!m_started) {
            m_started = true;
            for (GameObj *o : m_scenery)
                o->start();
            m_sign->setVisible(true);
            m_sign->start();
        }
        if (!correct) {
            effectId(QStringLiteral("race.res"), 3368);
            m_splats->wrongKey(session().rng());
        }
        m_accuracy->setVisible(true);
        refresh();
    }

    void onSecond() override { if (m_timed) refresh(); }

    void update(qint64) override
    {
        const int ev = m_pace ? 0 : 0;
        (void)ev;
    }

    // Pause stops the loops and the sign; the pace car stays drawn, frozen (round-5 report RR6).
    void onPaused(bool paused) override
    {
        if (m_started) {
            for (GameObj *o : m_scenery) {
                if (paused)
                    o->stop();
                else
                    o->start();
            }
            m_sign->setVisible(!paused);
            if (paused)
                m_sign->stop();
            else
                m_sign->start();
        }
    }

    void runEnd(int outcome) override
    {
        for (GameObj *o : m_scenery)
            o->stop();
        m_sign->stop();
        m_sign->setVisible(false);
        m_sign->pause(); // a looping sprite would otherwise restart itself behind the end box (RR5)
        shell().stopMusic();
        const bool fail = outcome == 3 || outcome == 4;
        if (fail)
            hideCountdown();
        QString movie = QStringLiteral("REWARD.FLC");
        QPoint pos(0, 19);
        if (fail) {
            movie = m_bg == 3103 ? QStringLiteral("rfsnow.flc") : m_bg == 3101 ? QStringLiteral("rfgrass.flc") : QStringLiteral("rfdesert.flc");
            pos = QPoint(0, 0);
            m_pace->setVisible(false);
        }
        GameObj *film = add(contentFlc(shell(), movie), GameObj::Kind::OneShot, 5, 100, pos);
        film->setHideWhenDone(false); // the fail movie's last frame stays behind the end box (RR7)
        film->restart();
        QTimer::singleShot(qMax(1000, film->anim().frameCount() * film->anim().frameDelayMs()) + 2000, this, [this, outcome]() {
            const QString extra = outcome == 4 ? shell().str(7303) : outcome == 3 ? shell().str(7300) : QString();
            const QString text = resultText();
            showEndDialog(extra.isEmpty() ? text : extra);
        });
    }

private:
    void refresh()
    {
        const quint32 keys = typing().keystrokes();
        const int speedPct = keys <= 10 ? 100 : adjusted() * 100 / qMax(1, m_gk);
        const int progress = int(keys * 100 / qMax(1, int(m_text.size())));
        m_pace->setPace(speedPct, progress);
        m_accuracy->setGaugeValue(int(accuracyFraction(keys, typing().errors()) * 100));
        m_speedGauge->setGaugeValue(int(speed() / (mode() == 1 ? 5 : 1)));
        m_line->update(m_text, typing().typedRow(), item().flag(3));
    }

    int m_bg = 3102, m_gk = 40;
    bool m_started = false, m_timed = false;
    GameObj *m_pace = nullptr, *m_sign = nullptr, *m_accuracy = nullptr, *m_speedGauge = nullptr;
    std::vector<GameObj *> m_scenery;
    std::unique_ptr<Splats> m_splats;
};

// ==================================================================== Space Junk
class SpaceJunk : public GameBase
{
public:
    explicit SpaceJunk(Shell &s) : GameBase(s, 9, QStringLiteral("mvSpace.fsc")) { m_introVoice = 3264; }

protected:
    void configure(LessonItem &item) override { item.setFlag(3, true); }

    QString prepareText(const QString &text) override
    {
        const int gk = goal() > 0 ? goal() : 20;
        m_n = qBound(1, gk / 10, 6);
        QString out;
        for (const QString &w : GameBase::prepareText(text).split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            for (int i = 0; i < m_n; ++i)
                out += w + QLatin1Char(' ');
        }
        return out.trimmed();
    }

    void setup() override
    {
        Shell &sh = shell();
        sh.setBackground(3149);
        playTheme(QStringLiteral("SPTHEME.WAV"));
        const QColor c[5] = {QColor(255, 255, 255), QColor(255, 255, 255), QColor(0, 0, 255), QColor(255, 0, 0), QColor(0, 0, 0)};
        m_line = new SingleLineWindow(sh.stage(), QRect(148, 356, 276, 48), c, session().user().settings.display == 1);
        m_ship = add(anim(2460), GameObj::Kind::Plain, 2, 500, QPoint(290, 180));
        m_explosion = add(anim(2470), GameObj::Kind::OneShot, 99, 50, QPoint(210, 125), false);
        m_explosion->setHideWhenDone(true);
        m_shot = add(anim(2461), GameObj::Kind::Mover, 10, 1000, QPoint(280, 180), false);
        m_health = add(anim(2471), GameObj::Kind::Single, 0, 100, QPoint(560, 385));
        m_readout = std::make_unique<Readout>(sh, QRect(58, 342, 32, 18), Fonts::font(Fonts::Arial));
        m_gk = (goal() > 0 ? goal() : 20);
        m_junkRate = 3 * (mode() == 1 ? m_gk / 5 : m_gk) + 100;
        spawn();
        m_line->update(m_text, typing().typedRow(), true);
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        if (typed == 8)
            return;
        if (!m_started) {
            m_started = true;
            if (m_junk) {
                m_junk->setVisible(true);
                m_junk->start();
            }
        }
        if (!correct) {
            effectId(QStringLiteral("space.res"), 3284);
        } else {
            const int pos = typing().position();
            const bool wordEnd = pos >= m_text.size() || m_text[pos] == QLatin1Char(' ');
            if (wordEnd && ++m_counted >= m_n) {
                m_counted = 0;
                if (m_junk && m_junk->visible()) {
                    m_shot->setPath(280, 180, m_junk->x(), m_junk->y(), 6);
                    m_shot->setVisible(true);
                    m_shot->start();
                }
            }
        }
        m_line->update(m_text, typing().typedRow(), true);
    }

    void onSecond() override
    {
        if (typing().started())
            m_readout->set(QString::number(speed()));
    }

    void update(qint64) override
    {
        if (!m_junk)
            return;
        // Collision of the shot with the junk.
        if (m_shot->visible() && m_junk->visible() && m_shot->bounds().intersects(m_junk->bounds())) {
            m_explosion->setPos(m_junk->x() - 70, m_junk->y() - 50);
            m_explosion->setVisible(true);
            m_explosion->restart();
            effectId(QStringLiteral("space.res"), 3285);
            m_shot->setVisible(false);
            m_shot->stop();
            retire();
            return;
        }
        // The junk reaches the ship.
        if (m_junk->visible() && m_started && qAbs(m_junk->x() - 280) < 10 && qAbs(m_junk->y() - 180) < 12) {
            m_explosion->setPos(210, 130);
            m_explosion->setVisible(true);
            m_explosion->restart();
            effectId(QStringLiteral("space.res"), 3286);
            m_damage += 2;
            m_health->setFrame(m_damage);
            retire();
            if (m_damage >= 20) {
                forceEnd(4);
                return;
            }
        }
        if (!m_junk->visible() && m_started && !m_explosion->visible() && m_running2())
            spawn();
    }

    void runEnd(int outcome) override
    {
        m_line->setVisible(false); // the typing box is hidden at the end (spec 06p1 §6.3)
        shell().stopMusic();
        const bool win = outcome == 5;
        GameObj *film = add(contentFlc(shell(), win ? QStringLiteral("SPACRWRD.FLC") : QStringLiteral("SPACFAIL.FLC")),
                            GameObj::Kind::OneShot, 50, 100, QPoint(134, 38));
        film->setHideWhenDone(true);
        film->restart();
        if (!win)
            effectId(QStringLiteral("space.res"), outcome == 4 ? 3371 : 3372);
        QTimer::singleShot(qMax(1000, film->anim().frameCount() * film->anim().frameDelayMs()), this, [this, win, outcome]() {
            playOnce(win ? QStringLiteral("SPWIN.WAV") : QStringLiteral("SPLOSE.WAV"));
            QTimer::singleShot(2000, this, [this, outcome]() {
                const QString text = outcome == 4 ? shell().str(55) : outcome == 3 ? shell().str(7300) : resultText();
                if (outcome == 4)
                    resultText();
                showEndDialog(text);
            });
        });
    }

private:
    bool m_running2() const { return running(); }

    void spawn()
    {
        static const int kinds[13] = {2466, 2475, 2465, 2469, 2472, 2474, 2462, 2468, 2464, 2467, 2463, 2476, 2473};
        static const int sx[13] = {20, 620, 20, 620, 620, 620, 20, 620, 20, 620, 20, 20, 620};
        static const int sy[13] = {200, 20, 175, 195, 210, 225, 70, 70, 90, 125, 125, 150, 180};
        static const int aim[13] = {40, 9, 42, 17, 17, 18, 44, 10, 43, 12, 41, 42, 17};
        const int k = randomInt(1, 13) - 1;
        const int p = randomInt(1, 13) - 1;
        auto o = std::make_unique<GameObj>(shell(), anim(kinds[k]), GameObj::Kind::Mover, 5, m_junkRate);
        o->setPos(sx[p], sy[p]);
        o->setPath(sx[p], sy[p], 280, 180, 6);
        o->setVisible(m_started);
        if (m_started)
            o->start();
        m_junk = o.get();
        m_objects.push_back(std::move(o));
        m_ship->setFrame(aim[p]);
    }

    void retire()
    {
        m_junk->setVisible(false);
        m_junk->stop();
        m_junk->hit = false;
    }

    bool m_started = false;
    int m_n = 1, m_counted = 0, m_gk = 20, m_junkRate = 160, m_damage = 0;
    GameObj *m_ship = nullptr, *m_explosion = nullptr, *m_shot = nullptr, *m_health = nullptr, *m_junk = nullptr;
    std::unique_ptr<Readout> m_readout;
};

// =================================================================== Shark Attack
class SharkAttack : public GameBase
{
public:
    explicit SharkAttack(Shell &s) : GameBase(s, 7, QStringLiteral("mvSub.fsc")) { m_introVoice = 3258; }

protected:
    void setup() override
    {
        Shell &sh = shell();
        sh.setBackground(3152);
        playTheme(QStringLiteral("SuTheme.wav"));
        if (mode() == 1)
            bitmapSprite(sh, 3147, QPoint(303, 70));
        const QColor c[5] = {QColor(162, 164, 231), QColor(82, 91, 132), QColor(239, 255, 239), QColor(53, 106, 162), QColor(0, 0, 0)};
        m_line = new SingleLineWindow(sh.stage(), QRect(150, 355, 300, 53), c, session().user().settings.display == 1);
        static const int creatures[6][4] = {{2488, 348, 230, 50}, {2483, 52, 118, 50}, {2484, 53, 182, 120}, {2486, 207, 204, 25}, {2482, 53, 149, 50}, {2478, 207, 110, 60}};
        for (int i = 0; i < 6; ++i) {
            GameObj *o = add(anim(creatures[i][0]), GameObj::Kind::OneShot, 5 + i, creatures[i][3], QPoint(creatures[i][1], creatures[i][2]), false);
            o->setHideWhenDone(true);
            m_creatures.push_back(o);
        }
        m_shark = add(anim(2487), GameObj::Kind::Gauge, 2, 100, QPoint(354, 24));
        m_distance = add(anim(2485), GameObj::Kind::Gauge, 0, 100, QPoint(126, 48));
        m_shark->setFrame(m_shark->frameCount() * 25 / 100);
        m_distance->setFrame(m_distance->frameCount() * 25 / 100);
        m_shark->setGaugeValue(25);
        m_distance->setGaugeValue(25);
        GameObj *window = add(anim(2477), GameObj::Kind::Loop, 0, 100, QPoint(56, 252));
        window->setLoop(true);
        window->start();
        static const int splatIds[3] = {2479, 2480, 2481};
        m_splats = std::make_unique<Splats>(sh, m_objects, std::vector<int>(splatIds, splatIds + 3), 24, QRect(90, 125, 390, 105), 20, 0);
        m_readout = std::make_unique<Readout>(sh, QRect(310, 53, 30, 16), Fonts::font(Fonts::ArialBold));
        m_readout->set(QStringLiteral("00"));
        m_threshold = 10 * session().course().level() + 25;
        m_gk = goal();
        m_timed = item().option(4);
        if (m_timed) {
            const int limit = item().rec.timeLimit ? item().rec.timeLimit : gameTimeLimit(int(m_text.size()), mode(), m_gk > 0 ? m_gk : 20);
            startTimer(limit);
            showCountdown(QPoint(305, 26), 0x3E, 0xEB);
        }
        pickCreature();
        m_creatureTimer.setInterval(4000);
        connect(&m_creatureTimer, &QTimer::timeout, this, [this]() { pickCreature(); });
        m_creatureTimer.start();
        m_line->update(m_text, typing().typedRow(), false);
    }

    void shutdown() override
    {
        m_creatureTimer.stop();
        GameBase::shutdown();
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        if (typed == 8)
            return;
        if (!correct) {
            effectId(QStringLiteral("sub.res"), 3558);
            m_splats->wrongKey(session().rng());
        }
        m_line->update(m_text, typing().typedRow(), false);
    }

    void onSecond() override
    {
        effectId(QStringLiteral("sub.res"), 3559 + randomInt(0, 3));
        if (typing().started())
            m_readout->set(QString::number(speed()));
        if (typing().started() && ++m_seconds > 5 && m_timed) {
            const int Sa = adjusted();
            const int s = m_gk != 0 ? Sa * 100 / m_gk : 1;
            const int E = item().rec.maxErrors + 1;
            int v = s - s * (int(typing().errors()) * 100 / qMax(1, E)) / 100 - m_threshold;
            v = qMax(v, 0);
            m_shark->setGaugeValue(100 - v);
            m_distance->setGaugeValue(100 - v);
            if (m_shark->frame() >= m_shark->frameCount() - 1) {
                m_eaten = true;
                forceEnd(4);
            }
        }
    }

    void runEnd(int outcome) override
    {
        m_creatureTimer.stop();
        shell().stopMusic();
        const bool win = outcome == 5 && !m_eaten;
        playOnce(win ? QStringLiteral("SUWIN.wav") : QStringLiteral("SULOSE.wav"));
        if (!win) {
            hideCountdown(); // blank after a failure, still shown behind the success box
            m_shark->setFrame(m_shark->frameCount() - 1);
            m_distance->setFrame(m_distance->frameCount() - 1);
        }
        // The modal result movie (552x240 at (46,97)), then two seconds, then the end dialog.
        const QString movie = shell().install().contentFile(win ? QStringLiteral("subrward.smk") : QStringLiteral("subfail.smk"));
        auto after = [this, outcome]() { QTimer::singleShot(2000, this, [this, outcome]() { showSubEnd(outcome); }); };
        if (!shell().playMovie(movie, QPoint(46, 97), false, after, true))
            after();
    }

    void showSubEnd(int outcome)
    {
        {
            QString text;
            if (m_eaten)
                text = shell().str(58);
            else if (outcome == 4)
                text = shell().str(56);
            else if (outcome == 3)
                text = shell().str(57);
            const QString result = resultText();
            showEndDialog(text.isEmpty() ? result : text);
        }
    }

private:
    void pickCreature()
    {
        int i;
        do {
            i = randomInt(0, 5);
        } while (i == m_lastCreature && m_creatures.size() > 1);
        m_lastCreature = i;
        m_creatures[size_t(i)]->setVisible(true);
        m_creatures[size_t(i)]->restart();
    }

    QTimer m_creatureTimer;
    std::vector<GameObj *> m_creatures;
    GameObj *m_shark = nullptr, *m_distance = nullptr;
    std::unique_ptr<Splats> m_splats;
    std::unique_ptr<Readout> m_readout;
    int m_lastCreature = -1, m_threshold = 25, m_gk = 0, m_seconds = 0;
    bool m_timed = false, m_eaten = false;
};

} // namespace

void registerGames1(Shell &shell)
{
    shell.registerFeature(QStringLiteral("Chameleon"), [](Shell &s) { return new Chameleon(s); });
    shell.registerFeature(QStringLiteral("Race"), [](Shell &s) { return new RoadRace(s); });
    shell.registerFeature(QStringLiteral("Space"), [](Shell &s) { return new SpaceJunk(s); });
    shell.registerFeature(QStringLiteral("Sub"), [](Shell &s) { return new SharkAttack(s); });
}

} // namespace qe
