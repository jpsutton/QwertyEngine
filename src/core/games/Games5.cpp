// SPDX-License-Identifier: GPL-3.0-or-later
// Far Off Adventures (spec 06p2 §4).
#include "games/Game.h"
#include "games/GameKit.h"

#include "session/Session.h"

#include <cmath>
#include <deque>
#include <functional>
#include <map>

namespace qe {

using namespace gamekit;

namespace {

// Tunables (spec 06p2 §4.3), compiled-in defaults.
constexpr int kSlack = 150;
constexpr int kCharsBeforeAdjust = 8;
constexpr int kWeightedChars = 14;
constexpr double kMaxCourse = 7.0;
constexpr int kAltHi = 15, kAltLo = 280, kAltUnits = 23;
constexpr int kStepMs = 50; // Undocumented\MoveDelayTime

struct LevelTune {
    int bpm;
    double correct, incorrect;
    double inSync, outSync, noSync;
};
constexpr LevelTune kLevels[3] = {
    {50, 0.25, -1.00, 2.0, -2.0, -1.0},
    {130, 0.10, -1.50, 1.0, -6.0, -3.0},
    {200, 0.05, -1.50, 1.0, -6.0, -6.0},
};

struct DestInfo {
    int image, landX, landY, imgY, stopX;
    const char *music;
    int sights[3], sightY[3], sightZ[3], sounds[3];
};
const DestInfo kDest[3] = {
    {2750, 535, 150, 111, 350, "fgshadow.wav", {2900, 2901, 2902}, {150, 230, 90}, {17, 13, 17}, {4406, 4407, 4408}},
    {2751, 550, 180, 131, 280, "fghiergp.wav", {2920, 2921, 2922}, {215, 230, 90}, {17, 17, 17}, {4409, 4410, 4411}},
    {2752, 462, 97, 66, 370, "fglotus.wav", {2910, 2911, 2912}, {150, 90, 265}, {17, 17, 17}, {4403, 4404, 4405}},
};

class FarOffAdventures : public GameBase
{
public:
    explicit FarOffAdventures(Shell &s) : GameBase(s, 5, QStringLiteral("mvFly.fsc")) {}

protected:
    void configure(LessonItem &item) override
    {
        item.setFlag(0, false);  // errors do not stop the cursor
        item.setOption(9, true); // no Backspace
        item.rec.maxErrors = 65535; // unlimited
        m_builderLimit = item.rec.timeLimit;
        // Spec 06p2 §6.2: the text is made at least 45 x game-seconds characters long (4050 for 90 s)
        // by appending a space and the item text again; it is practically never finished.
        const QString base = item.rec.text;
        const int minLen = 45 * (m_secInGames > 0 ? m_secInGames : m_builderLimit > 0 ? m_builderLimit : 90);
        if (!base.trimmed().isEmpty()) {
            while (item.rec.text.size() < minLen)
                item.rec.text += QLatin1Char(' ') + base;
        }
    }

    QByteArray fly(int id) { return assets().data(QStringLiteral("fly.res"), id); }

    void setup() override
    {
        Shell &sh = shell();
        sh.setBackground(3164);
        m_level = qBound(0, int(session().course().level()), 2);
        m_tune = kLevels[m_level];

        // Destination rotation: stored value is dest + 1 (spec 06p2 §4.2).
        UserRecord &u = session().user();
        const qint32 r = qint32(u.stats.gameRotation);
        m_dest = ((r + 1) % 3 + 3) % 3;
        u.stats.gameRotation = quint32(m_dest + 1);

        // Music and intro voice.
        QString music = m_level == 0 ? QStringLiteral("fgbackbeg.wav") : m_level == 1 ? QStringLiteral("fgbackint.wav") : QStringLiteral("fgbackadv.wav");
        if (m_level == 2 && randomInt(200, 300) == 228)
            music = QStringLiteral("fgbackadv2.wav");
        playTheme(music);
        m_introVoice = 3713 + randomInt(0, 3);

        // Scene.
        static const int riverY[5] = {309, 282, 258, 241, 222};
        for (int i = 0; i < 5; ++i)
            add(fly(2705 + i), GameObj::Kind::Loop, 18 - 2 * i, 100, QPoint(0, riverY[i]))->start();
        m_sun = add(fly(2710), GameObj::Kind::Loop, 2, 100, QPoint(78, 30));
        m_sun->start();
        m_cliff = add(fly(2720), GameObj::Kind::Plain, 22, 100, QPoint(0, 101));
        startTimed(m_cliff, 0, 101, -500, 101, 6);
        m_launch = add(contentFlc(sh, QStringLiteral("Blnc.flc")), GameObj::Kind::OneShot, 28, 100, QPoint(24, 69));
        m_launch->setHideWhenDone(true);
        m_launch->restart();

        m_machN = add(fly(2700), GameObj::Kind::Loop, 28, 100, QPoint(260, 90), false);
        m_machT = add(fly(2800), GameObj::Kind::Loop, 28, 100, QPoint(260, 90), false);
        m_machN->start();
        m_machT->start();
        m_mx = 260;
        m_my = 90;

        // The altimeter and the compass are on screen from the start, before the first key (round-6 FO5).
        m_alt = add(fly(4340), GameObj::Kind::Single, 24, 100, QPoint(500, 360), true);
        m_alt->setFrame(kAltUnits / 2 + 1);
        m_compass = add(fly(2600), GameObj::Kind::Plain, 25, 50, QPoint(20, 360), true); // shown, stopped (FO5)
        m_last = now();
        rebuildStrip();
        m_secInGames = 90;
    }

    // ------------------------------------------------------------- keys
    bool onKeyBefore(ushort typed, QChar) override
    {
        if (typed == 8 || m_ending)
            return false;
        if (!m_flight)
            startFlight();
        return true;
    }

    void onKeyAfter(ushort typed, bool correct) override
    {
        const double t = double(m_gt);
        // Rhythm classification.
        int cls = 0;
        // Store t; the pre-filled entries count, so the period adapts from the very first key:
        // period = (t - t[-n]) div n with n = WeightedCharCount (spec 06p2 §4.5).
        m_hist.push_back(m_gt);
        if (m_hist.size() > size_t(kWeightedChars) + 1)
            m_hist.pop_front();
        ++m_realKeys;
        if (m_hist.size() == size_t(kWeightedChars) + 1)
            m_period = double((m_hist.back() - m_hist.front()) / kWeightedChars);
        Sync s;
        if (t < m_expected - kSlack) {
            s = Sync::Out;
            cls = -10;
        } else if (t <= m_expected + kSlack) {
            s = Sync::In;
        } else {
            s = Sync::Out;
            cls = 10;
        }
        m_expected = t + m_period;
        ++m_keys;
        // The result is passed on only from the warm-up keystroke on (spec 06p2 §4.5); a tile
        // gets the class stored by the previous keystroke (spec 06p2 §4.6).
        m_typedRow.push_back({QChar(typed), correct, m_prevClass});
        if (m_keys >= kCharsBeforeAdjust) {
            if (!m_warm)
                warmUp();
            if (s == Sync::In)
                ++m_inSync;
            setSync(s);
            m_prevClass = cls;
        }

        // Course.
        if (correct) {
            if (m_course < 0)
                m_course += m_tune.correct;
            if (m_turbulence) {
                m_turbulence = false;
                refreshMachine();
            }
        } else {
            effectId(QStringLiteral("fly.res"), 3283);
            if (m_course <= -kMaxCourse) {
                rebuildStrip();
                lose(1);
                return;
            }
            m_course += m_tune.incorrect;
            m_turbulence = true;
            refreshMachine();
            if (m_gt - m_lastWrongSound >= 2000 || m_lastWrongSound < 0) {
                m_lastWrongSound = m_gt;
                effectId(QStringLiteral("fly.res"), 4402);
            }
        }
        updateCompass();
        rebuildStrip();
    }

    void onPaused(bool paused) override
    {
        if (!paused)
            m_last = now();
    }

    // ------------------------------------------------------------- per tick
    void update(qint64 t) override
    {
        qint64 dt = t - m_last;
        m_last = t;
        dt = qBound(qint64(0), dt, qint64(200));
        m_gt += dt;

        // The launch animation hands over to the machine.
        if (!m_machineShown && m_launch && !m_launch->started() && !m_launch->visible())
            showMachine();

        stepTimed();
        runScheduled();
        if (m_flight && !m_losing)
            flightStep(dt);
        else if (m_machineShown && !m_losing && !m_ending)
            jitter(dt);
        updateSights();
    }

    void runEnd(int outcome) override
    {
        m_ending = true;
        if (outcome == 4) {
            m_losing = true;
            m_beatRunning = false;
            return crashSequence();
        }
        // The text was finished (or the game stopped): input stops and the flight goes on to the
        // normal landing (spec 06p2 §4.7 step 8). No dialog yet.
        m_endRequested = true;
        if (m_approachArrived)
            doLanding();
        else if (!m_approachStarted && !m_warm)
            startApproach(); // the game timers never started

    }

private:
    enum class Sync { None, In, Out, Missed };

    struct Timed {
        GameObj *obj;
        double x0, y0, x1, y1;
        qint64 t0;
        double seconds;
        bool done = false;
        std::function<void()> then;
    };
    struct Typed {
        QChar c;
        bool ok;
        int cls;
    };
    struct Sight {
        GameObj *obj;
        int sound;
        qint64 nextSound;
    };

    // ---- scheduling in game time
    void after(qint64 ms, std::function<void()> fn) { m_scheduled.push_back({m_gt + ms, std::move(fn)}); }

    void runScheduled()
    {
        for (size_t i = 0; i < m_scheduled.size();) {
            if (m_gt >= m_scheduled[i].first) {
                auto fn = std::move(m_scheduled[i].second);
                m_scheduled.erase(m_scheduled.begin() + long(i));
                fn();
            } else {
                ++i;
            }
        }
    }

    void startTimed(GameObj *o, double x0, double y0, double x1, double y1, double seconds, std::function<void()> then = {})
    {
        o->setPos(x0, y0);
        o->setVisible(true);
        m_timed.push_back({o, x0, y0, x1, y1, m_gt, seconds, false, std::move(then)});
    }

    void stepTimed()
    {
        for (size_t i = 0; i < m_timed.size(); ++i) {
            Timed &m = m_timed[i];
            if (m.done)
                continue;
            const double total = m.seconds * 1000 / kStepMs;
            const double n = qMin(total, double(int((m_gt - m.t0) / kStepMs)));
            const double f = total > 0 ? n / total : 1;
            m.obj->setPos(m.x0 + (m.x1 - m.x0) * f, m.y0 + (m.y1 - m.y0) * f);
            if (n >= total) {
                m.done = true;
                auto then = std::move(m.then);
                if (then)
                    then();
            }
        }
        // Drop finished movers (callbacks may append, so work on indexes).
        for (size_t i = 0; i < m_timed.size();) {
            if (m_timed[i].done)
                m_timed.erase(m_timed.begin() + long(i));
            else
                ++i;
        }
    }

    // ---- machine
    void showMachine()
    {
        m_machineShown = true;
        if (m_launch)
            m_launch->setVisible(false);
        refreshMachine();
    }

    void refreshMachine()
    {
        if (!m_machineShown)
            return;
        m_machN->setVisible(!m_turbulence && !m_machineHidden);
        m_machT->setVisible(m_turbulence && !m_machineHidden);
        m_machN->setPos(m_mx, m_my);
        m_machT->setPos(m_mx, m_my);
    }

    void hideMachine()
    {
        m_machineHidden = true;
        m_machN->setVisible(false);
        m_machT->setVisible(false);
    }

    // The first keystroke: the beat detector, the typing strip and the cloud timer start; the machine
    // still appears only when the launch animation ends.
    void startFlight()
    {
        m_flight = true;
        m_flightStart = m_gt;
        m_alt->setVisible(true);
        m_alt->setFrame(kAltUnits / 2 + 1);
        m_compass->setVisible(true);
        updateCompass();
        // Beat detector: history pre-filled with synthetic keystrokes one period apart.
        m_period = 60000.0 / m_tune.bpm;
        for (int i = kWeightedChars; i >= 1; --i)
            m_hist.push_back(m_gt - qint64(i * m_period));
        m_expected = double(m_gt);
        m_beatRunning = true;
        m_nextCloud = m_gt + 20000;
    }

    // The warm-up keystroke (the 8th): the one-second tick and the sight / landing timers start.
    void warmUp()
    {
        m_warm = true;
        m_nextTick = m_gt + 1000;
        int L = m_secInGames;
        if (L <= 0 && m_builderLimit > 0)
            L = m_builderLimit;
        const qint64 len = qint64(L) * 1000;
        const int stopProg = mode() == 1 ? 140 : 50;
        for (int k = 1; k <= 3; ++k) {
            after(len * k / 4, [this, k, stopProg]() {
                if (m_ending || m_losing)
                    return;
                if (int(speed()) <= stopProg || m_sunStopped)
                    spawnSight(k - 1);
            });
        }
        after(len, [this]() {
            if (!m_losing && !m_approachStarted)
                startApproach();
        });
    }

    void setSync(Sync s, qint64 at = -1)
    {
        if (s != m_sync) {
            m_sync = s;
            m_nextChange = at >= 0 ? at : m_gt; // only a real change of state re-bases the step clock
        }
    }

    // The machine wanders sideways from the moment it appears, also before the first key (spec 06p2 §4.5).
    void jitter(qint64 dt)
    {
        // Horizontal jitter on a 1 ms virtual tick.
        m_jitter += dt;
        int n = 0;
        while (m_jitter >= 1 && n++ < 400) {
            --m_jitter;
            if (randomInt(0, 100) < 6) {
                m_mx += randomInt(-2, 2);
                moveMachine();
            }
        }
        m_jitter = 0;
    }

    void flightStep(qint64 dt)
    {
        // The beat clock and the altitude steps run on a 1 ms virtual tick, as the original's
        // back-to-back updates do (spec 06p2 §4.5): a step every ~1001 ms on a fixed phase.
        const qint64 from = qMax<qint64>(m_gt - qMin<qint64>(dt, 200) + 1, 0);
        for (qint64 t = from; t <= m_gt; ++t) {
            // Missed beat.
            if (m_warm && m_beatRunning && double(t) > m_expected + kSlack) {
                setSync(Sync::Missed, t);
                m_expected = double(t) + m_period;
            }
            // Altitude: one step per update at most, no catch-up.
            if (m_sync != Sync::None && t > m_nextChange) {
                // The half-steps are integers: NoSync is scaled by the integer multiplier 2.
                const double d = m_sync == Sync::In ? std::trunc(-m_tune.inSync)
                               : m_sync == Sync::Out ? std::trunc(-m_tune.outSync)
                                                     : std::trunc(-m_tune.noSync * 2.0);
                const double y1 = m_my + d;
                const double y2 = qMin(y1, double(kAltLo));
                const double y3 = y2 + d;
                if (y3 > kAltHi && y3 < kAltLo)
                    m_my = y3;
                m_nextChange = t + 1000;
                moveMachine();
            }
        }
        jitter(dt);
        // One-second tick.
        if (m_warm && !m_endRequested && m_gt >= m_nextTick) {
            m_nextTick += 1000;
            const int alt = currentAltitude();
            m_alt->setFrame(qBound(0, alt, m_alt->frameCount() - 1));
            updateCompass();
            if (int(speed()) > (mode() == 1 ? 140 : 50) && !m_sunStopped) {
                m_sunStopped = true;
                m_sun->stop();
            }
            if (alt < 1) {
                lose(2);
                return;
            }
        }
        // Clouds.
        if (m_gt >= m_nextCloud) {
            m_nextCloud += 20000;
            spawnCloud();
        }
    }

    int currentAltitude() const
    {
        const double range = kAltLo - kAltHi;
        return qMax(0, int(kAltUnits - kAltUnits * (m_my + kAltHi) / range));
    }

    void moveMachine()
    {
        m_machN->setPos(m_mx, m_my);
        m_machT->setPos(m_mx, m_my);
    }

    void updateCompass()
    {
        const int n = qMin(int(std::abs(int(m_course))), 6);
        if (n == m_compassN && m_compassSet)
            return;
        const bool grew = n > m_compassN;
        const bool toZero = n == 0 && m_compassN > 0;
        m_compassN = n;
        m_compassSet = true;
        const QPoint p(20, 360);
        const bool visible = m_compass->visible();
        m_compass->setVisible(false);
        m_compass->stop();
        m_compass = add(fly(grew ? 2600 + n : 2610 + n), grew ? GameObj::Kind::OneShot : GameObj::Kind::Plain, 25, 50, p, visible);
        if (grew)
            m_compass->restart();
        if (toZero)
            effectId(QStringLiteral("fly.res"), 4401);
    }

    // ---- typing strip (spec 06p2 §4.6)
    QByteArray tile(int id)
    {
        auto it = m_tiles.find(id);
        if (it == m_tiles.end())
            it = m_tiles.emplace(id, fly(id)).first;
        return it->second;
    }

    void rebuildStrip()
    {
        m_strip.clear();
        if (m_stripHidden)
            return;
        Shell &sh = shell();
        const int keys = int(m_typedRow.size());
        const int s = qMax(0, keys - 5);
        auto tileId = [](QChar c, int base) { return base + (c.unicode() >= 32 && c.unicode() <= 126 ? c.unicode() : 32); };
        // Upper row: 13 tiles of the text from position s (spec 06p2 §4.6).
        for (int k = 0; k < 13 && s + k < m_text.size(); ++k) {
            auto g = std::make_unique<AnimSprite>(sh.stage(), tile(tileId(m_text[s + k], 4000)), QPoint(132 + k * 29, 364), 30);
            g->setVisible(true);
            m_strip.push_back(std::move(g));
        }
        // Lower row: keystrokes s .. s+4 under the upper tiles of the same positions.
        for (int k = 0; k < 5 && s + k < keys; ++k) {
            const Typed &t = m_typedRow[size_t(s + k)];
            auto g = std::make_unique<AnimSprite>(sh.stage(), tile(tileId(t.c, t.ok ? 4000 : 4200)), QPoint(132 + k * 29, 409 + t.cls), 30);
            g->setVisible(true);
            m_strip.push_back(std::move(g));
        }
    }

    // ---- sights, clouds
    void spawnSight(int k)
    {
        const DestInfo &d = kDest[m_dest];
        GameObj *o = add(fly(d.sights[k]), GameObj::Kind::Loop, d.sightZ[k], 100, QPoint(640, d.sightY[k]));
        o->start();
        startTimed(o, 640, d.sightY[k], -500, d.sightY[k], 15, [o]() { o->setVisible(false); });
        m_sights.push_back({o, d.sounds[k], m_gt});
    }

    void updateSights()
    {
        for (Sight &s : m_sights) {
            if (!s.obj->visible() || m_ending)
                continue;
            if (m_gt >= s.nextSound) {
                s.nextSound = m_gt + 2000;
                effectId(QStringLiteral("fly.res"), s.sound);
            }
        }
    }

    void spawnCloud()
    {
        const int id = randomInt(2740, 2745);
        const int y = id <= 2743 ? 85 : 40;
        GameObj *o = add(fly(id), GameObj::Kind::Loop, 3, 100, QPoint(640, y));
        o->start();
        startTimed(o, 640, y, -500, y, 25, [o]() { o->setVisible(false); });
        m_clouds.push_back(o);
    }

    // ---- landing (spec 06p2 §4.7)
    void startApproach()
    {
        m_approachStarted = true;
        const DestInfo &d = kDest[m_dest];
        GameObj *img = add(fly(d.image), GameObj::Kind::Plain, 15, 100, QPoint(640, d.imgY));
        startTimed(img, 640, d.imgY, d.stopX, d.imgY, 6, [this]() {
            m_approachArrived = true;
            if (m_crashed)
                return;
            m_beatRunning = false;
            if (m_endRequested)
                doLanding();
            else
                forceEnd(5);
        });
    }

    void doLanding()
    {
        if (m_landing)
            return;
        m_landing = true;
        m_stripHidden = true;
        m_strip.clear();
        hideMachine();
        const DestInfo &d = kDest[m_dest];
        GameObj *m = add(fly(2701), GameObj::Kind::Loop, 28, 100, QPoint(int(m_mx), int(m_my)));
        m->start();
        startTimed(m, m_mx, m_my, d.landX, d.landY, 2, [this, m]() {
            // A plain 1.5 s sleep in the original: nothing updates meanwhile (spec 06p2 §4.7 step 7).
            for (auto &o : m_objects)
                o->pause();
            after(1500, [this, m]() {
                for (auto &o : m_objects)
                    o->unpause();
                m->setVisible(false);
                shell().stopMusic();
                playOnce(QString::fromLatin1(kDest[m_dest].music));
                // The arrival movie (a key or click skips it), then the end dialog.
                static const char *movies[3] = {"Nshd.smk", "Shgl.smk", "Elot.smk"};
                const QString file = shell().install().contentFile(QString::fromLatin1(movies[m_dest]));
                if (!shell().playMovie(file, QPoint(0, 0), false, [this]() { finish(false); }, true))
                    after(3000, [this]() { finish(false); });
            });
        });
    }

    void lose(int kind)
    {
        if (m_ending)
            return;
        m_loseKind = kind;
        m_crashed = true;
        if (kind == 1) {
            // Blown off course: both strip rows are hidden in the same step (spec 06p2 §4.8, FO7).
            m_stripHidden = true;
            m_strip.clear();
        } else {
            m_beatRunning = false; // the altitude crash keeps the strip, frozen
        }
        forceEnd(4);
    }

    void crashSequence()
    {
        // The typing strip is stopped, not hidden: it stays frozen behind the crash box (spec 06p2 §4.8).
        if (m_cliff)
            m_cliff->setVisible(false);
        hideMachine();
        const double crashY = 309 - 25 - 45;
        GameObj *m = add(fly(2715), GameObj::Kind::OneShot, 28, 100, QPoint(int(m_mx), int(m_my))); // falls once and stays (FO6)
        m->restart();
        startTimed(m, m_mx, m_my, m_mx, crashY, 1, [this]() {
            m_sun->stop();
            shell().stopMusic();
            playOnce(QStringLiteral("fgcrlndg.wav"));
            for (Sight &s : m_sights)
                s.obj->setVisible(false);
            for (GameObj *c : m_clouds)
                c->setVisible(false);
            after(3000, [this]() { finish(true); });
        });
    }

    void finish(bool lost)
    {
        const QString standard = resultText();
        QString text;
        if (lost) {
            if (m_loseKind == 1)
                text = shell().install().exeText("You have made too many errors and", QStringLiteral("You have made too many errors and were blown off course."));
            else
                text = shell().install().exeText("You have typed too many letters out of", QStringLiteral("You have typed too many letters out of rhythm and crashed."));
        } else {
            const int keys = int(typing().keystrokes());
            const int pct = keys > 0 ? int(qint64(m_inSync) * 100 / keys) : 0;
            QString line = shell().install().exeText("You typed %d%c of the keys", QStringLiteral("You typed %d%c of the keys in rhythm."));
            line.replace(QStringLiteral("%d"), QString::number(pct)).replace(QStringLiteral("%c"), QStringLiteral("%"));
            text = standard + line;
        }
        showEndDialog(text);
    }

    // data
    int m_level = 0, m_dest = 0, m_secInGames = 90, m_builderLimit = 0;
    LevelTune m_tune{};
    GameObj *m_sun = nullptr, *m_cliff = nullptr, *m_launch = nullptr, *m_machN = nullptr, *m_machT = nullptr, *m_alt = nullptr, *m_compass = nullptr;
    double m_mx = 260, m_my = 90;
    bool m_machineShown = false, m_machineHidden = false, m_turbulence = false, m_sunStopped = false;
    bool m_flight = false, m_ending = false, m_crashed = false, m_endRequested = false, m_approachStarted = false, m_approachArrived = false;
    bool m_landing = false, m_stripHidden = false, m_beatRunning = false, m_compassSet = false;
    bool m_warm = false, m_losing = false;
    int m_keys = 0, m_prevClass = 0;
    int m_loseKind = 0, m_compassN = 0, m_realKeys = 0, m_inSync = 0;
    qint64 m_last = 0, m_gt = 0, m_flightStart = 0, m_nextTick = 0, m_nextCloud = 0, m_nextChange = 0, m_jitter = 0, m_lastWrongSound = -1;
    double m_course = 0, m_period = 1000, m_expected = 0;
    Sync m_sync = Sync::None;
    std::deque<qint64> m_hist;
    std::vector<Typed> m_typedRow;
    std::vector<std::unique_ptr<AnimSprite>> m_strip;
    std::map<int, QByteArray> m_tiles;
    std::vector<Timed> m_timed;
    std::vector<std::pair<qint64, std::function<void()>>> m_scheduled;
    std::vector<Sight> m_sights;
    std::vector<GameObj *> m_clouds;
};

} // namespace

void registerGames5(Shell &shell)
{
    shell.registerFeature(QStringLiteral("FLY"), [](Shell &s) { return new FarOffAdventures(s); });
}

} // namespace qe
