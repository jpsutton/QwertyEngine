// SPDX-License-Identifier: GPL-3.0-or-later
// The settings sheet: Typing, Audio and User pages (spec 05 §5.4, spec 07 §2.3).
#include "features/Settings.h"

#include "session/Session.h"
#include "shell/Controls.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QFile>
#include <QMap>
#include <QRegularExpression>
#include <QTextStream>

#include <memory>

namespace qe {

namespace {

const QPoint kPage(8, 35); // page origin inside the 523x431 board (the wizard's page origin)
constexpr int kTyping = 0, kAudio = 1, kUser = 2;

struct RadioSpec {
    int id, x, y, group, index, help;
};

enum Group {
    Backspace, Eol, Spacing, Font, Display, Timer, Hands, Keyboard,
    Voice, Music, Sound,
    Mode, Games, Age, Full,
    GroupCount
};

const RadioSpec kRadios[] = {
    {1239, 118, 229, Backspace, 0, 7409}, {1245, 164, 229, Backspace, 1, 7410},
    {1241, 401, 76, Eol, 0, 7411},        {1242, 449, 75, Eol, 1, 7412},
    {1243, 402, 104, Spacing, 0, 7413},   {1244, 450, 103, Spacing, 1, 7414},
    {1246, 145, 73, Font, 0, 7415},       {1247, 145, 95, Font, 1, 7416},
    {1253, 403, 141, Display, 0, 7422},   {1254, 402, 164, Display, 1, 7423},
    {2102, 118, 136, Timer, 0, 7441},     {2103, 163, 136, Timer, 1, 7442},
    {2096, 118, 174, Hands, 0, 63675},    {2095, 163, 173, Hands, 1, 63677},
    {1366, 330, 196, Keyboard, 0, 63700}, {1367, 329, 216, Keyboard, 1, 63701},
    {2089, 392, 104, Voice, 0, 7430},     {2090, 444, 104, Voice, 1, 7431},
    {2091, 394, 149, Music, 0, 7432},     {2092, 443, 149, Music, 1, 7433},
    {2017, 395, 196, Sound, 0, 7436},     {2016, 443, 197, Sound, 1, 7437},
    {101, 23, 59, Mode, 0, 7420},         {102, 152, 60, Mode, 1, 7421},
    {103, 27, 185, Games, 0, 7417},       {1341, 27, 210, Games, 1, 7418},   {1342, 27, 235, Games, 2, 7419},
    {2639, 256, 94, Age, 0, 63681},       {2640, 257, 118, Age, 1, 63683},   {2641, 256, 143, Age, 2, 63685},
    {1339, 396, 233, Full, 0, 63679},     {1340, 447, 233, Full, 1, 63679},
};

int groupTab(int g)
{
    return g <= Keyboard ? kTyping : g <= Sound ? kAudio : kUser;
}

struct Entry {
    QString title, file;
};

struct State;

// The dialog: forwards the pointer and keys to the music list box.
class SettingsDialog : public GraphicDialog
{
public:
    SettingsDialog(Shell &shell, int board) : GraphicDialog(shell, board) {}
    std::function<bool(const QPoint &, Qt::MouseButton)> pressHook;
    std::function<bool(const QPoint &)> releaseHook;
    std::function<bool(const QPoint &)> moveHook;
    std::function<bool(QKeyEvent *)> keyHook;
    std::function<void()> removeHook;

    void mousePress(const QPoint &p, Qt::MouseButton b) override
    {
        if (pressHook && pressHook(p, b))
            return;
        GraphicDialog::mousePress(p, b);
    }
    void mouseRelease(const QPoint &p, Qt::MouseButton b) override
    {
        if (releaseHook && releaseHook(p))
            return;
        GraphicDialog::mouseRelease(p, b);
    }
    void mouseMove(const QPoint &p) override
    {
        if (moveHook && moveHook(p))
            return;
        GraphicDialog::mouseMove(p);
    }
    void keyPress(QKeyEvent *e) override
    {
        if (keyHook && keyHook(e))
            return;
        GraphicDialog::keyPress(e);
    }
    void remove() override
    {
        if (removeHook)
            removeHook();
        GraphicDialog::remove();
    }
};

struct State {
    Shell *shell = nullptr;
    SettingsDialog *dlg = nullptr;
    int tab = kTyping;
    bool visited[3] = {false, false, false};
    int value[GroupCount] = {};
    int goal = 0;
    QString musicFile;
    std::vector<Entry> music;
    std::unique_ptr<ListBox> list;
    SpritePtr help;
    bool voiceVoiced = false;
};

QString toText(const QByteArray &raw) { return QString::fromLatin1(raw); }

void loadMusic(State &s)
{
    s.music.clear();
    const QString path = s.shell->install().dataFile(QStringLiteral("MUSICBKG.vcf"));
    if (path.isEmpty())
        return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return;
    for (const QString &raw : toText(f.readAll()).split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (!line.startsWith(QLatin1Char('"')))
            continue;
        const int close = line.indexOf(QLatin1Char('"'), 1);
        if (close < 0)
            continue;
        Entry e;
        e.title = line.mid(1, close - 1);
        e.file = line.mid(close + 1).trimmed().split(QRegularExpression(QStringLiteral("[ \t]+")), Qt::SkipEmptyParts).value(0);
        if (!e.file.isEmpty())
            s.music.push_back(e);
    }
}

QString baseName(const QString &n)
{
    QString b = n.mid(n.lastIndexOf(QLatin1Char('\\')) + 1);
    b = b.mid(b.lastIndexOf(QLatin1Char('/')) + 1);
    return b.toLower();
}

void load(State &s)
{
    const Session &se = *s.shell->session();
    const SettingsInfo &st = se.user().settings;
    const UserInfo &u = se.user().user;
    s.value[Backspace] = st.s[9] ? 1 : 0;
    s.value[Eol] = st.s[10] ? 0 : 1;
    s.value[Spacing] = st.s[7] ? 0 : 1;
    s.value[Font] = st.font ? 1 : 0;
    s.value[Display] = st.display ? 1 : 0;
    s.value[Timer] = st.s[4] ? 0 : 1;
    s.value[Hands] = st.s[8] ? 0 : 1;
    s.value[Keyboard] = u.keyboardStyle ? 1 : 0;
    s.value[Voice] = st.s[13] ? 0 : 1;
    s.value[Music] = st.s[12] ? 0 : 1;
    s.value[Sound] = st.soundEffects ? 0 : 1;
    s.value[Mode] = st.typingMode ? 1 : 0;
    s.value[Games] = qBound(0, int(st.gameFrequency), 2);
    s.value[Age] = qBound(0, int(u.ageGroup), 2);
    s.value[Full] = st.fullScreen ? 0 : 1;
    s.goal = u.mode[size_t(se.mode())].userGoal;
    s.musicFile = se.musicFile();
}

void defaults(State &s)
{
    const int t = s.tab;
    for (int g = 0; g < GroupCount; ++g) {
        if (groupTab(g) != t)
            continue;
        if (t == kUser && (g == Age || g == Full))
            continue; // age, full screen and goal are kept
        s.value[g] = (g == Games) ? 1 : 0;
    }
    if (t == kAudio) {
        s.musicFile = s.shell->install().ini().value(QStringLiteral("BackgroundMusic"), QStringLiteral("file"), QStringLiteral("Easy.wav"));
    }
}

int minGoal(int mode) { return mode == 1 ? 100 : 25; }

void setHelp(State &s, int stringId)
{
    const QString text = stringId ? s.shell->str(stringId) : QString();
    QFont f = Fonts::font(Fonts::Arial);
    s.help->image = renderText(text, QSize(450, 30), f, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
    s.help->source = s.help->image.rect();
    s.shell->stage().touch();
}

void showTab(const std::shared_ptr<State> &s);

void apply(State &s)
{
    Shell &sh = *s.shell;
    Session &se = *sh.session();
    SettingsInfo &st = se.user().settings;
    UserInfo &u = se.user().user;
    const int oldMode = se.mode();
    if (s.visited[kTyping]) {
        st.s[9] = quint16(s.value[Backspace]);
        st.s[10] = quint16(s.value[Eol] ? 0 : 1);
        st.s[7] = quint16(s.value[Spacing] ? 0 : 1);
        st.font = quint16(s.value[Font]);
        st.display = quint16(s.value[Display]);
        st.s[4] = quint16(s.value[Timer] ? 0 : 1);
        st.s[8] = quint16(s.value[Hands] ? 0 : 1);
        u.keyboardStyle = quint16(s.value[Keyboard]);
    }
    if (s.visited[kAudio]) {
        st.s[13] = quint16(s.value[Voice] ? 0 : 1);
        st.s[12] = quint16(s.value[Music] ? 0 : 1);
        st.soundEffects = quint16(s.value[Sound] ? 0 : (sh.install().digitalAudio() ? 2 : 1));
        st.musicFile = s.musicFile;
        se.applyPrefs(sh.prefs());
        if (st.s[12] && !s.musicFile.isEmpty())
            sh.playMusic(s.musicFile, true);
        else
            sh.stopMusic();
    }
    if (s.visited[kUser]) {
        st.typingMode = quint16(s.value[Mode]);
        st.gameFrequency = quint16(s.value[Games]);
        u.ageGroup = quint16(s.value[Age]);
        st.fullScreen = quint16(s.value[Full] ? 0 : 1);
        se.user().user.mode[size_t(se.mode())].userGoal = quint16(s.goal);
        se.refreshRequirements();
        const bool wantFull = s.value[Full] == 0;
        const bool isFull = sh.install().ini().value(QStringLiteral("Undocumented"), QStringLiteral("SwitchMode"), QStringLiteral("1")) != QLatin1String("0");
        if (wantFull != isFull)
            sh.showMessage(sh.str(7554), {1}, {});
    }
    se.save();
    // Re-evaluate what depends on the settings (spec 03 §7.1).
    const QString here = sh.currentHistoryEntry();
    if (here.compare(QStringLiteral("mvGmHl.fsc"), Qt::CaseInsensitive) == 0)
        sh.setElement(QStringLiteral("IDC_SPACE_GAME"), se.mode() == 1 ? ButtonOp::Disable : ButtonOp::Enable);
    else if (here.compare(QStringLiteral("mvClsRm.fsc"), Qt::CaseInsensitive) == 0 && (oldMode != se.mode() || s.visited[kUser]))
        sh.navigate(QStringLiteral("mvClsRm.fsc"));
}

bool validateGoal(State &s)
{
    if (!s.visited[kUser])
        return true;
    const int min = minGoal(s.value[Mode]);
    if (s.goal >= min)
        return true;
    Shell &sh = *s.shell;
    QString msg = sh.install().exeText("Please enter a goal speed of at least", QStringLiteral("Please enter a goal speed of at least %d"));
    s.goal = min;
    if (EditBox *e = s.dlg->edit(1344))
        e->setText(QString::number(min));
    sh.showMessage(msg.replace(QStringLiteral("%d"), QString::number(min)), {1}, {});
    return false;
}

void showTab(const std::shared_ptr<State> &sp)
{
    State &s = *sp;
    SettingsDialog *d = s.dlg;
    Shell &sh = *s.shell;
    s.visited[s.tab] = true;
    d->clearPage();
    static const int boards[3] = {11501, 11500, 11503};
    d->setBoard(boards[s.tab]);
    s.list.reset();

    // Frame: tabs (Audio, User, Typing left to right), bottom buttons.
    d->addTab(12581, QPoint(217, 5));
    d->addTab(12582, QPoint(315, 5));
    d->addTab(12580, QPoint(418, 5));
    d->setChecked(12580, s.tab == kTyping);
    d->setChecked(12581, s.tab == kAudio);
    d->setChecked(12582, s.tab == kUser);
    d->addButton(1265, QPoint(28, 395));
    d->addButton(12584, QPoint(200, 395));
    d->addButton(12585, QPoint(421, 395));

    for (const RadioSpec &r : kRadios) {
        if (groupTab(r.group) != s.tab)
            continue;
        d->addRadio(r.id, QPoint(r.x, r.y) + kPage);
        d->setChecked(r.id, s.value[r.group] == r.index);
    }
    // The help strip: a sprite redrawn from the hover callback.
    s.help = std::make_shared<Sprite>();
    s.help->pos = d->origin() + kPage + QPoint(40, 305);
    s.help->z = 1002;
    s.help->passThrough = true;
    sh.stage().add(s.help);

    static const int pageHelp[3] = {7427, 7428, 7438};
    setHelp(s, pageHelp[s.tab]);

    if (s.tab == kAudio) {
        // The music list.
        const QRect rect(QPoint(11, 99) + kPage + d->origin(), QSize(200, 191));
        s.list = std::make_unique<ListBox>(sh.assets(), sh.stage(), 2051, rect, false, 20, 1003);
        QStringList titles;
        for (const Entry &e : s.music)
            titles << e.title;
        s.list->setItems(titles);
        for (size_t i = 0; i < s.music.size(); ++i) {
            if (baseName(s.music[i].file) == baseName(s.musicFile))
                s.list->setCurrentRow(int(i));
        }
        s.list->setEnabled(s.value[Music] == 0);
        s.list->onSelectionChanged = [sp]() {
            State &st = *sp;
            const int row = st.list->currentRow();
            if (row < 0 || row >= int(st.music.size()))
                return;
            st.musicFile = st.music[size_t(row)].file;
            if (st.value[Music] == 0)
                st.shell->playMusic(st.musicFile, true); // preview
        };
    } else if (s.tab == kUser) {
        EditBox *e = d->addEdit(1344, QRect(QPoint(417, 165) + kPage, QSize(33, 25)));
        Shell &shr = sh;
        (void)shr;
        QFont large = Fonts::font(Fonts::Dialog);
        e->setFont(large);
        e->setCentered(true);
        e->setMaxLength(5);
        e->setValidator([](QChar c) { return c.isDigit(); });
        e->setText(QString::number(s.goal));
        e->onChanged = [sp]() { sp->goal = qMin(32767, sp->dlg->edit(1344)->text().toInt()); };
        d->setFocusEdit(1344);
    }
    if (!s.voiceVoiced && sh.prefs().voice) {
        s.voiceVoiced = true;
        if (sh.playVoiceOnce(QStringLiteral("SettingsWizard"), 3374)) {
        }
    }
}

} // namespace

void openSettings(Shell &shell, int firstTab)
{
    if (!shell.session() || !shell.session()->loggedIn())
        return;
    auto s = std::make_shared<State>();
    s->shell = &shell;
    s->tab = qBound(0, firstTab, 2);
    load(*s);
    loadMusic(*s);

    auto *d = new SettingsDialog(shell, 11501);
    s->dlg = d;
    d->setOrigin(QPoint(57, 22));
    d->setCloseOnButton(false);
    d->setCancelResult(0);
    d->beginPage();

    d->setOnButton([s](int id) {
        State &st = *s;
        switch (id) {
        case 12580: case 12581: case 12582: {
            const int tab = id == 12580 ? kTyping : id == 12581 ? kAudio : kUser;
            if (tab != st.tab) {
                if (st.tab == kUser && !validateGoal(st))
                    return;
                st.shell->stage().remove(st.help);
                st.tab = tab;
                showTab(s);
            }
            break;
        }
        case 12584:
            defaults(st);
            st.shell->stage().remove(st.help);
            showTab(s);
            break;
        case 12585:
            if (!validateGoal(st))
                return;
            st.shell->stage().remove(st.help);
            st.list.reset();
            apply(st);
            st.dlg->close(1);
            break;
        case 1265:
            st.shell->stage().remove(st.help);
            st.list.reset();
            st.dlg->close(0);
            break;
        default: {
            for (const RadioSpec &r : kRadios) {
                if (r.id != id)
                    continue;
                st.value[r.group] = r.index;
                for (const RadioSpec &o : kRadios)
                    if (o.group == r.group)
                        st.dlg->setChecked(o.id, o.index == r.index);
                if (r.group == Voice && r.index == 1)
                    st.shell->fadeVoice(500);
                if (r.group == Music) {
                    if (st.list)
                        st.list->setEnabled(r.index == 0);
                    if (r.index == 1)
                        st.shell->stopMusic();
                    else if (!st.musicFile.isEmpty())
                        st.shell->playMusic(st.musicFile, true);
                }
                if (r.group == Mode) {
                    // The goal shown belongs to the chosen mode.
                    const Session &se = *st.shell->session();
                    st.goal = se.user().user.mode[size_t(r.index)].userGoal;
                }
                break;
            }
            break;
        }
        }
    });
    d->setOnHover([s](int id) {
        State &st = *s;
        if (!st.help)
            return;
        int help = 0;
        for (const RadioSpec &r : kRadios)
            if (r.id == id)
                help = r.help;
        if (id == 2051)
            help = 7429;
        setHelp(st, help);
    });
    d->pressHook = [s](const QPoint &p, Qt::MouseButton b) {
        State &st = *s;
        if (st.list && st.list->mousePress(p, b, st.shell->now())) {
            return true;
        }
        if (st.tab == kUser) {
            // The spin control beside the goal edit: upper half up, lower half down.
            const QRect spin(QPoint(454, 165) + kPage + st.dlg->origin(), QSize(29, 25));
            if (spin.contains(p)) {
                const int step = p.y() < spin.center().y() ? 1 : -1;
                st.goal = qBound(0, st.goal + step, 32767);
                if (EditBox *e = st.dlg->edit(1344))
                    e->setText(QString::number(st.goal));
                return true;
            }
        }
        return false;
    };
    d->releaseHook = [s](const QPoint &p) { return s->list && s->list->mouseRelease(p); };
    d->moveHook = [s](const QPoint &p) {
        if (s->list && s->list->mouseMove(p))
            return true;
        if (s->list && s->list->rect().contains(p) && s->help)
            setHelp(*s, 7429);
        return false;
    };
    d->keyHook = [s](QKeyEvent *e) {
        State &st = *s;
        if (e->key() == Qt::Key_Escape) {
            st.shell->stage().remove(st.help);
            st.list.reset();
            st.dlg->close(0);
            return true;
        }
        if (st.tab == kUser && (e->key() == Qt::Key_Up || e->key() == Qt::Key_Down)) {
            st.goal = qBound(0, st.goal + (e->key() == Qt::Key_Up ? 1 : -1), 32767);
            if (EditBox *ed = st.dlg->edit(1344))
                ed->setText(QString::number(st.goal));
            return true;
        }
        return st.list && st.list->keyPress(e);
    };
    d->removeHook = [s]() {
        s->list.reset();
        if (s->help)
            s->shell->stage().remove(s->help);
    };
    showTab(s);
    d->open();
}

void registerSettingsActions(Shell &shell)
{
    shell.registerAction(QStringLiteral("TypingPrefs"), [](Shell &s) { openSettings(s, kTyping); });
    shell.registerAction(QStringLiteral("AudioPrefs"), [](Shell &s) { openSettings(s, kAudio); });
    shell.registerAction(QStringLiteral("UserPrefs"), [](Shell &s) { openSettings(s, kUser); });
    shell.registerAction(QStringLiteral("SystemPrefs"), [](Shell &) {});
}

} // namespace qe
