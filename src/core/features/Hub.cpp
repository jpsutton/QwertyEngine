// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/Hub.h"

#include "features/Registration.h"
#include "lessons/Scoring.h"
#include "session/Session.h"
#include "shell/Controls.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QPainter>
#include <QTimer>

namespace qe {

// ----------------------------------------------------------------- quit dialog

void openQuitDialog(Shell &shell, std::function<void(int)> result)
{
    auto *d = new GraphicDialog(shell, 3010);
    d->addButton(6, QPoint(101, 195));
    d->addButton(7, QPoint(237, 195));
    d->addButton(2070, QPoint(99, 241));
    d->setFocusButton(7); // Enter means No
    d->setCancelResult(7);
    if (shell.session() && shell.session()->loggedIn())
        shell.playVoiceId(3271);
    d->setOnButton([&shell, result](int id) {
        if (id == 6 || id == 7)
            shell.fadeVoice(500);
        if (result)
            result(id);
    });
    d->open();
}

void openPlacementPrompt(Shell &shell)
{
    auto *d = new GraphicDialog(shell, 3012);
    d->addButton(1224, QPoint(24, 175));
    d->addButton(1226, QPoint(210, 175));
    d->addButton(2, QPoint(315, 225));
    d->setFocusButton(1224);
    d->setCancelResult(2);
    shell.playVoiceId(3281);
    d->setOnButton([&shell](int id) {
        if (id == 1224) {
            shell.fadeVoice(500);
            shell.navigate(QStringLiteral("mvLesson.fsc"));
        } else if (id == 1226) {
            shell.fadeVoice(500);
            if (shell.session())
                shell.session()->course().setPlacementPending(false);
            shell.navigate(QStringLiteral("mvLesson.fsc"));
        } else {
            // Back to the previous history entry (the TryLesson click itself is the last).
            const QStringList h = shell.history();
            if (h.size() >= 2)
                shell.navigate(QStringLiteral("GOBACK"));
        }
    });
    d->open();
}

namespace {

// ----------------------------------------------------------------------- login

class LoginFeature : public Feature
{
public:
    explicit LoginFeature(Shell &shell) : Feature(shell) {}

    void start() override
    {
        Shell &sh = shell();
        Session &session = *sh.session();
        sh.setAppMode(4);
        refreshList();
        sh.setControl(12129, ButtonOp::Disable);
        showHelp(63659);
        if (ListBox *l = sh.listBox(1293)) {
            l->onSelectionChanged = [this]() { shell().setControl(12129, ButtonOp::Enable); };
            l->onActivated = [this]() { enter(); };
        }
        // Greeting, then the once-per-session keys are cleared (spec 08 §6).
        if (sh.prefs().voice)
            sh.playVoiceId(session.rng().range(3740, 3741));
        sh.clearOnceKeys();
    }

    QString controlClicked(int id) override
    {
        switch (id) {
        case 12129:
            enter();
            return QString();
        case 12511:
            openQuitDialog(shell(), [this](int result) { quit(result); });
            return QString();
        case 12164:
            return QStringLiteral("mvUsrMan.fsc");
        default:
            return QString();
        }
    }

    void controlHover(int id) override
    {
        showHelp(id == 12129 ? 63660 : id == 12164 ? 63661 : id == 12511 ? 63662 : 63659);
    }

    void mouseMove(const QPoint &p) override
    {
        ListBox *l = shell().listBox(1293);
        if (l && l->rect().contains(p))
            showHelp(63663);
        else if (!shell().controlHot(12129) || !shell().controlHot(12164)) {
            showHelp(63659);
        } else {
            Hot *a = shell().controlHot(12129), *b = shell().controlHot(12164), *c = shell().controlHot(12511);
            // Disabled controls report no hover, so over one the default (empty) help shows.
            auto over = [&](Hot *h) { return h && !h->disabled && h->sprite->hits(p); };
            const bool overButton = over(a) || over(b) || over(c);
            if (!overButton)
                showHelp(63659);
        }
    }

    bool keyPress(QKeyEvent *e) override
    {
        if (ListBox *l = shell().listBox(1293)) {
            if (l->keyPress(e))
                return true;
        }
        return false;
    }

private:
    void showHelp(int stringId)
    {
        if (TextBox *t = shell().textBox(1007))
            t->setText(shell().str(stringId));
    }

    void refreshList()
    {
        Session &session = *shell().session();
        QStringList names;
        names << shell().str(41316); // <Create New User>
        for (const auto &u : session.store().list())
            names << u.fullName;
        if (ListBox *l = shell().listBox(1293)) {
            // The first entry stays first; the users follow sorted.
            l->setItems(names);
        }
    }

    void enter()
    {
        ListBox *l = shell().listBox(1293);
        if (!l || l->currentRow() < 0)
            return;
        Session &session = *shell().session();
        const QString name = l->itemText(l->currentRow());
        if (l->currentRow() == 0) {
            if (session.loggedIn())
                session.logout();
            session.beginNewUser();
            runRegistration(shell(), [this](bool finished) {
                if (!finished)
                    return;
                Session &s = *shell().session();
                QString err;
                if (!s.finishNewUser(s.user().user.fullName.isEmpty() ? pendingName() : s.user().user.fullName, &err))
                    shell().showMessage(err);
                afterLogin();
            });
            return;
        }
        if (!(session.loggedIn() && session.user().user.fullName == name)) {
            session.logout();
            QString err;
            if (!session.login(name, &err)) {
                shell().showMessage(shell().str(41257));
                return;
            }
        }
        afterLogin();
    }

    QString pendingName() const { return shell().session()->user().user.fullName; }

    void afterLogin()
    {
        Session &session = *shell().session();
        session.applyPrefs(shell().prefs());
        shell().playMusic(session.musicFile(), true);
        shell().navigate(QStringLiteral("mvToCls.fsc"));
    }

    void quit(int result)
    {
        Session &session = *shell().session();
        if (result == 6) {
            session.saveAtLogout();
            session.store().purgeToDelete();
            shell().navigate(QStringLiteral("mvCredit.fsc"));
        } else if (result == 2070) {
            session.saveAtLogout();
            session.store().purgeToDelete();
        }
    }
};

// ------------------------------------------------------------- user manager

class UsrManFeature : public Feature
{
public:
    explicit UsrManFeature(Shell &shell) : Feature(shell) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setAppMode(4);
        refresh();
        sh.setControl(12162, ButtonOp::Disable);
        sh.setControl(12166, ButtonOp::Disable);
        showHelp(63664);
        if (ListBox *l = sh.listBox(1293)) {
            l->onSelectionChanged = [this]() {
                shell().setControl(12162, ButtonOp::Enable);
                shell().setControl(12166, ButtonOp::Enable);
            };
        }
        sh.playVoiceOnce(QStringLiteral("UserManIntro"), 3745);
    }

    QString controlClicked(int id) override
    {
        Session &session = *shell().session();
        ListBox *l = shell().listBox(1293);
        const QString name = l ? l->itemText(l->currentRow()) : QString();
        switch (id) {
        case 2202:
            return QStringLiteral("mvLogin.fsc");
        case 12162:
            if (name.isEmpty())
                break;
            shell().showMessage(shell().str(7405), {6, 7}, [this, name](int r) {
                if (r != 6)
                    return;
                Session &s = *shell().session();
                if (s.loggedIn())
                    s.logout();
                QString err;
                if (!s.store().remove(name, &err))
                    shell().showMessage(shell().str(7408));
                refresh();
            });
            break;
        case 12166: {
            if (name.isEmpty())
                break;
            const QString dest = shell().chooseFile(QStringLiteral("Export"), QStringLiteral("Mavis User Record (*.rec)"), true, name + QStringLiteral(".rec"));
            if (!dest.isEmpty()) {
                QString err;
                session.store().exportFile(name, dest, &err);
            }
            break;
        }
        case 12165: {
            const QString src = shell().chooseFile(QStringLiteral("Import"), QStringLiteral("Mavis User Record (*.rec)"), false);
            if (src.isEmpty())
                break;
            QString err;
            if (!session.store().importFile(src, &err))
                shell().showMessage(shell().str(41257));
            refresh();
            break;
        }
        default:
            break;
        }
        return QString();
    }

    void controlHover(int id) override
    {
        showHelp(id == 12165 ? 63665 : id == 12166 ? 63666 : id == 12162 ? 87 : id == 2202 ? 63667 : 63664);
    }

private:
    void showHelp(int stringId)
    {
        if (TextBox *t = shell().textBox(1007))
            t->setText(shell().str(stringId));
    }
    void refresh()
    {
        QStringList names;
        for (const auto &u : shell().session()->store().list())
            names << u.fullName;
        if (ListBox *l = shell().listBox(1293))
            l->setItems(names);
        shell().setControl(12162, ButtonOp::Disable);
        shell().setControl(12166, ButtonOp::Disable);
    }
};

// ---------------------------------------------------------------- classroom

// Glyph text of the classroom whiteboard: bitmap 2533 + (code - 32), 17 px high.
SpritePtr glyphLine(Shell &shell, const QString &text, const QPoint &pos, int z, int rightLimit = 0)
{
    struct G {
        QImage img;
        int x;
    };
    QList<G> glyphs;
    int x = pos.x();
    int height = 0;
    for (const QChar c : text) {
        const int code = c.unicode();
        if (code < 32 || code > 126)
            continue;
        const Bitmap bm = shell.assets().mavis(2533 + code - 32);
        if (bm.isNull())
            continue;
        const SpritePtr sp = makeBitmapSprite(bm, shell.stage().palette());
        glyphs.append({sp->image, x});
        x += sp->image.width();
        height = qMax(height, sp->image.height());
        if (rightLimit && x > rightLimit)
            break;
    }
    if (rightLimit) {
        while (!glyphs.isEmpty() && glyphs.last().x > rightLimit)
            glyphs.removeLast();
    }
    if (glyphs.isEmpty())
        return nullptr;
    const int left = glyphs.first().x;
    const int right = glyphs.last().x + glyphs.last().img.width();
    QImage line(right - left, height, QImage::Format_ARGB32_Premultiplied);
    line.fill(Qt::transparent);
    QPainter p(&line);
    for (const G &g : glyphs)
        p.drawImage(g.x - left, 0, g.img);
    p.end();
    SpritePtr s = spriteFromImage(line, QPoint(left, pos.y()), z);
    s->passThrough = true;
    return s;
}

class MainFeature : public Feature
{
public:
    explicit MainFeature(Shell &shell) : Feature(shell) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setAppMode(0);
        sh.applyCommonFeatureState();
        sh.setElement(QStringLiteral("IDC_SETTNGS"), ButtonOp::Enable);
        if (sh.prefs().voice) {
            if (!sh.onceKeySet(QStringLiteral("ClassIntro"))) {
                sh.setOnceKey(QStringLiteral("ClassIntro"));
                sh.playVoiceId(3272);
                m_tourStart = sh.now();
                m_tour.setInterval(500);
                connect(&m_tour, &QTimer::timeout, this, &MainFeature::tourTick);
                m_tour.start();
            } else if (!sh.onceKeySet(QStringLiteral("ClassRentry"))) {
                sh.setOnceKey(QStringLiteral("ClassRentry"));
                sh.playVoiceId(3266);
            }
        }
        m_refresh.setInterval(1500);
        connect(&m_refresh, &QTimer::timeout, this, &MainFeature::drawWhiteboard);
        m_refresh.start();
        drawWhiteboard();
    }

    void shutdown() override
    {
        clearBoard();
    }

    bool mousePress(const QPoint &, Qt::MouseButton b) override
    {
        if (b == Qt::LeftButton)
            abortTour();
        return false;
    }

    void applicationActivated(bool active) override
    {
        if (!active)
            abortTour();
    }

private:
    void tourTick()
    {
        Shell &sh = shell();
        if (!sh.prefs().voice) {
            m_tour.stop();
            return;
        }
        const qint64 t = sh.now() - m_tourStart;
        if (t > 15000) {
            sh.setElement(QStringLiteral("IDC_MEDIA_CTR"), ButtonOp::Enable);
            m_tour.stop();
        } else if (t > 12000) {
            sh.setElement(QStringLiteral("IDC_MEDIA_CTR"), ButtonOp::Highlight);
            sh.setElement(QStringLiteral("IDC_FUN_AND_GAMES"), ButtonOp::Enable);
        } else if (t > 8500) {
            sh.setElement(QStringLiteral("IDC_FUN_AND_GAMES"), ButtonOp::Highlight);
            sh.setElement(QStringLiteral("IDC_LESSON_AREA"), ButtonOp::Enable);
        } else if (t > 5000) {
            sh.setElement(QStringLiteral("IDC_LESSON_AREA"), ButtonOp::Highlight);
        }
    }

    void abortTour()
    {
        if (!m_tour.isActive())
            return;
        m_tour.stop();
        shell().fadeVoice(500);
        for (const char *n : {"IDC_MEDIA_CTR", "IDC_FUN_AND_GAMES", "IDC_LESSON_AREA"})
            shell().setElement(QLatin1String(n), ButtonOp::Enable);
    }

    void clearBoard()
    {
        for (const SpritePtr &s : m_board)
            shell().stage().remove(s);
        m_board.clear();
    }

    void drawWhiteboard()
    {
        Shell &sh = shell();
        if (!sh.session() || !sh.session()->loggedIn())
            return;
        clearBoard();
        Session &session = *sh.session();
        const int mode = session.mode();
        const ModeUser &mu = session.user().user.mode[size_t(mode)];
        auto addBitmap = [&](int id, const QPoint &pos, int z) {
            const Bitmap bm = sh.assets().mavis(id);
            if (bm.isNull())
                return;
            SpritePtr s = makeBitmapSprite(bm, sh.stage().palette());
            s->pos = pos;
            s->z = z;
            s->passThrough = true;
            sh.stage().add(s);
            m_board.append(s);
        };
        addBitmap(2633, QPoint(199, 147), 110);
        addBitmap(2628 + qBound(0, int(mu.level), 2), QPoint(200, 201), 120);
        addBitmap(mode == 1 ? 2631 : 2632, QPoint(206, 236), 120);

        // The name: at most 25 characters and a period, centred in the board's name area.
        const QString name = session.user().user.fullName.left(25) + QLatin1Char('.');
        const int x0 = 163 + (179 - 6 * int(name.size())) / 2;
        if (SpritePtr s = glyphLine(sh, name, QPoint(x0, 160), 120, 337)) {
            sh.stage().add(s);
            m_board.append(s);
        }
        // The adjusted speed of the rolling sum of the last results.
        const Triple &sum = session.user().stats.mode[size_t(mode)].recentSum;
        const quint32 speed = typingSpeed(mode, sum.keystrokes, sum.elapsedMs);
        const quint32 n = adjustedSpeed(speed, accuracyFraction(sum.keystrokes, sum.errors));
        QString num = QString::number(n);
        if (num.size() > 3)
            num = num.right(3);
        if (SpritePtr s = glyphLine(sh, num + QLatin1Char('.'), QPoint(280, 252), 120)) {
            sh.stage().add(s);
            m_board.append(s);
        }
    }

    QTimer m_tour;
    QTimer m_refresh;
    qint64 m_tourStart = 0;
    QList<SpritePtr> m_board;
};

// -------------------------------------------------------------- media center

class MediaCenterFeature : public Feature
{
public:
    explicit MediaCenterFeature(Shell &shell) : Feature(shell) {}

    void start() override
    {
        Shell &sh = shell();
        sh.applyCommonFeatureState();
        sh.setElement(QStringLiteral("IDC_SETTNGS"), ButtonOp::Enable);
        if (sh.prefs().voice) {
            if (!sh.onceKeySet(QStringLiteral("MediaIntro"))) {
                startTour();
            } else if (!sh.onceKeySet(QStringLiteral("MediaRentry"))) {
                sh.setOnceKey(QStringLiteral("MediaRentry"));
                sh.playVoiceId(3747);
            }
        }
    }

    void shutdown() override { endTour(false); }

    bool mousePress(const QPoint &, Qt::MouseButton b) override
    {
        if (b == Qt::LeftButton)
            endTour(true);
        return false;
    }
    void applicationActivated(bool active) override
    {
        if (!active)
            endTour(true);
    }

private:
    struct Row {
        int voice;
        const char *control;
        int ms;
    };
    static const Row *rows()
    {
        static const Row table[] = {{3747, nullptr, 2158},         {3748, "IDC_ERGONOMICS", 3062}, {3749, "IDC_PRACTICE", 3528},
                                    {3750, "IDC_VCR", 3430},       {3761, "IDC_LES_DESIGN", 3390}, {3762, "IDC_GLOBE", 4128}};
        return table;
    }
    static constexpr int kRows = 6;

    void startTour()
    {
        m_row = 0;
        m_rowStart = shell().now();
        shell().playVoiceId(rows()[0].voice);
        m_timer.setInterval(100);
        connect(&m_timer, &QTimer::timeout, this, &MediaCenterFeature::tick);
        m_timer.start();
    }

    void tick()
    {
        Shell &sh = shell();
        if (!sh.prefs().voice) {
            endTour(true);
            return;
        }
        if (sh.now() - m_rowStart < rows()[m_row].ms)
            return;
        if (rows()[m_row].control)
            sh.setElement(QLatin1String(rows()[m_row].control), ButtonOp::Enable);
        if (++m_row >= kRows) {
            endTour(false);
            return;
        }
        m_rowStart = sh.now();
        sh.playVoiceId(rows()[m_row].voice);
        if (rows()[m_row].control)
            sh.setElement(QLatin1String(rows()[m_row].control), ButtonOp::Highlight);
    }

    void endTour(bool abort)
    {
        if (!m_timer.isActive())
            return;
        m_timer.stop();
        if (abort)
            shell().fadeVoice(500);
        shell().setOnceKey(QStringLiteral("MediaIntro"));
        if (m_row < kRows && rows()[m_row].control)
            shell().setElement(QLatin1String(rows()[m_row].control), ButtonOp::Enable);
    }

    QTimer m_timer;
    int m_row = 0;
    qint64 m_rowStart = 0;
};

// ----------------------------------------------------------------- game hall

class GameHallFeature : public Feature
{
public:
    explicit GameHallFeature(Shell &shell) : Feature(shell) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setAppMode(2);
        sh.applyCommonFeatureState();
        if (sh.session() && sh.session()->mode() == 1)
            sh.setElement(QStringLiteral("IDC_SPACE_GAME"), ButtonOp::Disable);
        sh.playVoiceOnce(QStringLiteral("GameHall"),
                         sh.session() && sh.session()->rng().range(0, 1) == 0 ? QStringLiteral("GameHall01") : QStringLiteral("GameHall02"));
    }
};

} // namespace

void registerHubFeatures(Shell &shell)
{
    shell.registerFeature(QStringLiteral("Login"), [](Shell &s) { return new LoginFeature(s); });
    shell.registerFeature(QStringLiteral("UsrMan"), [](Shell &s) { return new UsrManFeature(s); });
    shell.registerFeature(QStringLiteral("Main"), [](Shell &s) { return new MainFeature(s); });
    shell.registerFeature(QStringLiteral("MediaCenter"), [](Shell &s) { return new MediaCenterFeature(s); });
    shell.registerFeature(QStringLiteral("GameHall"), [](Shell &s) { return new GameHallFeature(s); });

    shell.registerAction(QStringLiteral("ExitMavis"), [](Shell &s) {
        openQuitDialog(s, [&s](int result) {
            if (result == 6 || result == 2070) {
                if (s.session()) {
                    s.session()->saveAtLogout();
                    s.session()->store().purgeToDelete();
                }
                s.navigate(result == 6 ? QStringLiteral("mvCredit.fsc") : QStringLiteral("mvLogin.fsc"));
            }
        });
    });
    shell.registerAction(QStringLiteral("TryLesson"), [](Shell &s) {
        s.setAppMode(0);
        if (!s.session() || !s.session()->course().placementPending()) {
            s.navigate(QStringLiteral("mvLesson.fsc"));
            return;
        }
        openPlacementPrompt(s);
    });
}

} // namespace qe
