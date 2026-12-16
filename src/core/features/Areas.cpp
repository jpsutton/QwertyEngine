// SPDX-License-Identifier: GPL-3.0-or-later
// The Practice area, the Speed Test area and Keys & Fingers (spec 04 §13, spec 08 §4, §5.9).
#include "features/Areas.h"

#include "features/LessonDialogs.h"
#include "features/LessonRunner.h"
#include "features/Progress.h"
#include "features/TypingWindow.h"
#include "gfx/AnimSprite.h"
#include "lessons/CFormat.h"
#include "lessons/Evaluation.h"
#include "lessons/ItemBuilder.h"
#include "lessons/KeyMap.h"
#include "lessons/Scoring.h"
#include "lessons/TextGen.h"
#include "session/Session.h"
#include "shell/Controls.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QFile>
#include <QRegularExpression>

namespace qe {

namespace {

const QRect kAreaWindow(115, 24, 417, 280); // (115,24)-(532,304)

KeyMap::Kind keyboardKind(const Session &session)
{
    if (session.mode() == 1)
        return KeyMap::Keypad;
    return session.user().user.keyboardStyle ? KeyMap::Natural : KeyMap::Standard;
}

SpritePtr drawKeyboardPicture(Shell &sh, Session &session, int mode = -1)
{
    if (mode < 0)
        mode = session.mode();
    const int id = mode == 1 ? 2491 : (session.user().user.keyboardStyle ? 2490 : 2489);
    const Bitmap bm = sh.assets().mavis(id);
    if (bm.isNull())
        return nullptr;
    SpritePtr s = makeBitmapSprite(bm, sh.stage().palette());
    s->pos = QPoint(0, 310);
    s->z = 5;
    s->passThrough = true;
    sh.stage().add(s);
    return s;
}

// Leave an area: back to the screen loaded before it (the classroom when unknown).
void leaveArea(Shell &sh)
{
    const QString before = sh.screenBefore();
    sh.navigate(before.isEmpty() ? QStringLiteral("mvClsRm.fsc") : before);
}

// The Mavis panel of the lesson screen with bitmap push buttons in its lower-left column (spec 08 §5.9):
// a plain part of the screen, not a modal box.
class MavisPanel
{
public:
    explicit MavisPanel(Shell &sh) : m_shell(sh) {}
    ~MavisPanel() { clear(); }

    // Show `text` and the buttons (control id, panel-relative position); `onClick` gets the id.
    void show(const QString &text, const QList<QPair<int, QPoint>> &buttons, std::function<void(int)> onClick)
    {
        clear();
        m_onClick = std::move(onClick);
        const Bitmap bm = m_shell.assets().mavis(3154);
        if (!bm.isNull()) {
            m_board = makeBitmapSprite(bm, m_shell.stage().palette(), false);
            m_board->pos = QPoint(112, 27);
            m_board->z = 45;
            m_shell.stage().add(m_board);
        }
        m_text = std::make_shared<Sprite>();
        m_text->pos = QPoint(112 + 39, 27 + 20);
        m_text->z = 46;
        m_text->passThrough = true;
        m_text->image = renderText(text, QSize(372 - 39, 113 - 20), Fonts::font(Fonts::Dialog), Qt::black,
                                   Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap);
        m_text->source = m_text->image.rect();
        m_shell.stage().add(m_text);
        for (const auto &b : buttons) {
            Button btn;
            btn.id = b.first;
            const Bitmap bb = m_shell.assets().anyBitmap(b.first);
            btn.sprite = bb.isNull() ? std::make_shared<Sprite>() : makeBitmapSprite(bb, m_shell.stage().palette(), true, 0);
            btn.frameHeight = bb.isNull() ? 22 : bb.image.height() / 4;
            if (bb.isNull()) {
                btn.sprite->image = QImage(QSize(90, 22), QImage::Format_ARGB32_Premultiplied);
                btn.sprite->image.fill(QColor(160, 160, 160));
            }
            btn.sprite->pos = QPoint(112, 27) + b.second;
            btn.sprite->z = 47;
            btn.sprite->setFrame(0, btn.frameHeight);
            m_shell.stage().add(btn.sprite);
            m_buttons.push_back(btn);
        }
        m_shell.stage().touch();
    }

    void clear()
    {
        Stage &st = m_shell.stage();
        if (m_board)
            st.remove(m_board);
        if (m_text)
            st.remove(m_text);
        for (const Button &b : m_buttons)
            st.remove(b.sprite);
        m_board.reset();
        m_text.reset();
        m_buttons.clear();
        m_pressed = -1;
        st.touch();
    }

    bool active() const { return !m_buttons.empty(); }

    bool mouseMove(const QPoint &p)
    {
        if (!active())
            return false;
        for (size_t i = 0; i < m_buttons.size(); ++i)
            setFrame(i, int(i) == m_pressed ? 2 : m_buttons[i].sprite->rect().contains(p) ? 1 : 0);
        return false;
    }
    bool mousePress(const QPoint &p)
    {
        if (!active())
            return false;
        for (size_t i = 0; i < m_buttons.size(); ++i) {
            if (m_buttons[i].sprite->rect().contains(p)) {
                m_pressed = int(i);
                setFrame(i, 2);
                return true;
            }
        }
        return true; // the panel swallows clicks
    }
    bool mouseRelease(const QPoint &p)
    {
        if (m_pressed < 0)
            return false;
        const size_t i = size_t(m_pressed);
        m_pressed = -1;
        if (m_buttons[i].sprite->rect().contains(p) && m_onClick) {
            const int id = m_buttons[i].id;
            auto cb = m_onClick;
            cb(id);
        } else {
            setFrame(i, 0);
        }
        return true;
    }

private:
    struct Button {
        int id = 0;
        SpritePtr sprite;
        int frameHeight = 22;
    };
    void setFrame(size_t i, int frame)
    {
        m_buttons[i].sprite->setFrame(frame, m_buttons[i].frameHeight);
        m_shell.stage().touch();
    }

    Shell &m_shell;
    SpritePtr m_board, m_text;
    std::vector<Button> m_buttons;
    std::function<void(int)> m_onClick;
    int m_pressed = -1;
};

// Menu states of the areas (spec 03 §7.2, round-4 ST2): while typing Go To, Progress and Settings
// are off and Pause is on; otherwise Pause, Progress and Settings are off and Go To is on.
void setAreaState(Shell &sh, bool running)
{
    sh.applyCommonFeatureState();
    sh.setElement(QStringLiteral("IDC_TO_PROGRESS"), ButtonOp::Disable);
    sh.setElement(QStringLiteral("IDC_SETTNGS"), ButtonOp::Disable);
    sh.setElement(QStringLiteral("IDHELP"), ButtonOp::Enable);
    sh.setElement(QStringLiteral("IDC_EXIT"), ButtonOp::Enable);
    sh.setElement(QStringLiteral("IDC_PAUSE"), running ? ButtonOp::Enable : ButtonOp::Disable);
    sh.setElement(QStringLiteral("IDC_GOTO"), running ? ButtonOp::Disable : ButtonOp::Enable);
}

// Spec 04 §5.6: keep what can be typed, trim, a trailing '@' becomes CR.
QString filterImported(const QByteArray &raw, int mode, bool *truncated = nullptr)
{
    QByteArray bytes = raw;
    const int nul = bytes.indexOf('\0'); // the text ends at the first NUL
    if (nul >= 0)
        bytes.truncate(nul);
    if (bytes.size() > 36000) {
        bytes.truncate(36000);
        if (truncated)
            *truncated = true;
    }
    QString out;
    for (const char b : bytes) {
        const uchar c = uchar(b);
        const bool keep = mode == 1 ? ((c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '\r') : ((c >= 0x20 && c < 0x7F) || c == '\r');
        if (keep)
            out += QChar(c);
    }
    out = out.trimmed();
    if (out.endsWith(QLatin1Char('@'))) {
        out.chop(1);
        out += QLatin1Char('\r');
    }
    return out;
}

struct Numbers {
    int gross = 0, adjusted = 0, accuracy = 0;
};

Numbers numbersFor(int mode, quint32 chars, quint32 ms, quint32 keystrokes, quint32 errors)
{
    Numbers n;
    n.gross = int(typingSpeed(mode, chars, ms));
    n.adjusted = int(adjustedSpeed(quint32(n.gross), accuracyFraction(keystrokes, errors)));
    n.accuracy = accuracyTruncated(keystrokes, errors);
    return n;
}

// ================================================================== Practice area
class PracticeArea : public Feature
{
public:
    explicit PracticeArea(Shell &s) : Feature(s), m_session(*s.session()), m_runner(s, *s.session(), this) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setBackground(11004);
        sh.setAppMode(1);
        setAreaState(sh, false);
        m_keyboard = drawKeyboardPicture(sh, m_session);
        const int age = m_session.user().user.ageGroup;
        m_prefix = age == 2 ? QStringLiteral("A-") : age == 1 ? QStringLiteral("13-") : QStringLiteral("8-");
        m_runner.onEnd = [this](const LessonResult &r) { practiceEnded(r); };
        loadTop();
        if (ListBox *l = sh.listBox(12143))
            l->setFocused(true); // the list has the keyboard focus on entry (grey scroll bar, round-6 PR9)
    }

    void shutdown() override
    {
        m_runner.clear();
        shell().stage().remove(m_board);
        shell().stage().remove(m_keyboard); // nothing of this screen may stay behind
        m_keyboard.reset();
    }

    bool keyPress(QKeyEvent *e) override
    {
        if (!m_typing)
            return false;
        if (e->key() == Qt::Key_Escape) {
            pause();
            return true;
        }
        return m_runner.keyPress(e);
    }

    void pause() override
    {
        if (!m_typing)
            return;
        const int mode = m_item.rec.mode;
        const TypingSession &t = m_runner.typing();
        // The pause box shows the live meters, which lag one keystroke (round 9b PR-L).
        const LessonRunner::LiveStats ls = m_runner.liveStats();
        const quint32 keys = ls.keystrokes;
        const quint32 correct = keys > ls.errors ? keys - ls.errors : 0;
        const Numbers n = numbersFor(mode, ls.chars, ls.ms, keys, ls.errors);
        (void)t;
        const int acc = keys ? qBound(0, int(double(correct) / double(keys) * 100.0), 100) : 0;
        const QString text = formatC(shell().str(mode == 1 ? 32 : 23), {qMax(0, n.gross), qMax(0, n.adjusted), acc});
        m_runner.pauseWithText(1148, text, [this](int id) {
            if (id == 1275)
                beginPractice();
            else if (id == 1148)
                endPractice();
        });
    }

    void applicationActivated(bool active) override
    {
        if (!active)
            pause();
    }

    QString controlClicked(int id) override
    {
        if (m_typing)
            return QString();
        if (id == 12140)
            openSelected();
        else if (id == 12141)
            loadTop();
        else if (id == 12142)
            importFile();
        return QString();
    }

    void listSelectionChanged(int id) override
    {
        if (id != 12143)
            return;
        if (ListBox *l = shell().listBox(12143))
            setCaption(l->itemText(l->currentRow()));
    }

    void listActivated(int id) override
    {
        if (id == 12143)
            openSelected();
    }

private:
    struct Entry {
        QString name, target;
        int board = 0;
    };

    QString entryText(const QString &name)
    {
        const QByteArray raw = shell().assets().data(QStringLiteral("Practice.res"), m_prefix + name.toUpper());
        return QString::fromLatin1(raw);
    }

    static QStringList tokens(const QString &rest)
    {
        return rest.split(QRegularExpression(QStringLiteral("[ \t]+")), Qt::SkipEmptyParts);
    }

    void parseList(const QString &text, bool main)
    {
        m_entries.clear();
        for (const QString &raw : text.split(QLatin1Char('\n'))) {
            const QString line = raw.trimmed();
            if (!line.startsWith(QLatin1Char('"')))
                continue;
            const int close = line.indexOf(QLatin1Char('"'), 1);
            if (close < 0)
                continue;
            Entry e;
            e.name = line.mid(1, close - 1);
            const QStringList t = tokens(line.mid(close + 1));
            if (!t.isEmpty())
                e.target = t[0];
            if (main && t.size() > 1)
                e.board = t[1].toInt();
            m_entries.push_back(e);
        }
        m_lastListText = text;
        m_lastListMain = main;
        // The list box shows its rows sorted: keep the entries in the same order so a row opens its own entry.
        std::stable_sort(m_entries.begin(), m_entries.end(), [](const Entry &x, const Entry &y) {
            return x.name.compare(y.name, Qt::CaseInsensitive) < 0;
        });
        if (ListBox *l = shell().listBox(12143)) {
            QStringList names;
            for (const Entry &e : m_entries)
                names << e.name;
            l->setItems(names);
            if (!names.isEmpty())
                l->setCurrentRow(0); // the first row is selected on entry and after opening a category
        }
        shell().setControl(12141, m_inMain || m_session.mode() == 1 ? ButtonOp::Disable : ButtonOp::Enable);
    }

    void setCaption(const QString &text)
    {
        if (TextBox *t = shell().textBox(12144))
            t->setText(text);
    }

    void showBoard(int id)
    {
        shell().stage().remove(m_board);
        m_board.reset();
        if (!id)
            return;
        const Bitmap bm = shell().assets().mavis(id);
        if (bm.isNull())
            return;
        m_board = makeBitmapSprite(bm, shell().stage().palette(), false); // replaces the whole panel area
        m_board->pos = QPoint(116, 20);
        m_board->z = 3;
        m_board->passThrough = true;
        shell().stage().add(m_board);
    }

    // The category list (typing) or the number lists (10-key).
    void loadTop()
    {
        showBoard(0);
        if (m_session.mode() == 1) {
            parseList(entryText(QStringLiteral("TENKEY")), false);
            m_inMain = false;
            setCaption(QStringLiteral("Numbers"));
        } else {
            parseList(entryText(QStringLiteral("MAIN")), true);
            m_inMain = true;
            setCaption(QString());
        }
    }

    void openSelected()
    {
        ListBox *l = shell().listBox(12143);
        if (!l)
            return;
        const int row = l->currentRow();
        if (row < 0 || row >= int(m_entries.size()))
            return;
        const Entry e = m_entries[size_t(row)];
        if (m_inMain) {
            parseList(entryText(e.target), false);
            m_inMain = false;
            setCaption(QString()); // the caption shows an item's name once one is clicked
            shell().setControl(12141, ButtonOp::Enable);
            showBoard(e.board);
            return;
        }
        // A text item: strip any path and ".txt", upper-case.
        QString base = e.target;
        base = base.mid(base.lastIndexOf(QLatin1Char('\\')) + 1);
        base = base.mid(base.lastIndexOf(QLatin1Char('/')) + 1);
        if (base.endsWith(QLatin1String(".txt"), Qt::CaseInsensitive))
            base.chop(4);
        startText(filterImported(shell().assets().data(QStringLiteral("Practice.res"), m_prefix + base.toUpper()), m_session.mode()));
    }

    void importFile()
    {
        Shell &sh = shell();
        const QString path = sh.chooseFile(sh.str(28), QStringLiteral("*.txt"), false);
        if (path.isEmpty())
            return;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return;
        bool truncated = false;
        const QString text = filterImported(f.readAll(), m_session.mode(), &truncated);
        if (truncated)
            sh.showMessage(sh.str(7404), {1}, {});
        startText(text);
    }

    void setPickerVisible(bool v)
    {
        Shell &sh = shell();
        if (ListBox *l = sh.listBox(12143))
            l->setVisible(v);
        if (TextBox *t = sh.textBox(12144))
            t->setVisible(v);
        for (int id : {12140, 12141, 12142})
            sh.setControl(id, v ? ButtonOp::Show : ButtonOp::Hide);
        // The category board stays drawn behind the typing window (round 9b PR-B).
        sh.stage().touch();
    }

    void startText(const QString &text)
    {
        if (text.isEmpty())
            return;
        if (m_session.mode() == 1) {
            bool digit = false;
            for (const QChar c : text)
                digit |= c.isDigit();
            if (!digit) {
                shell().showMessage(shell().str(25), {1}, {});
                return;
            }
        }
        m_text = text;
        setPickerVisible(false);
        beginPractice();
    }

    void beginPractice()
    {
        m_runner.clear();
        m_item = itembuilder::practice(m_session, m_text);
        LessonRunner::Options o;
        o.windowRect = kAreaWindow;
        o.pie = false;
        o.appMode = 1;
        o.timeLimit = 0;
        o.errorLimit = 255;
        o.speedTick = true;
        m_typing = true;
        setAreaState(shell(), true);
        m_runner.begin(m_item, o);
    }

    void endPractice()
    {
        m_runner.clear();
        m_typing = false;
        setAreaState(shell(), false);
        setPickerVisible(true);
        if (!m_lastListText.isEmpty()) {
            parseList(m_lastListText, m_lastListMain); // the list is reloaded: top, first row selected
            setCaption(QString());
        }
        if (ListBox *l = shell().listBox(12143))
            l->setFocused(true); // the list has the focus again (round-7 PR10)
    }

    void practiceEnded(const LessonResult &r)
    {
        // Practice: the hands keep the pose of the last character and the counter goes blank (round 9b PR-H).
        m_runner.finishDisplay(false, false);
        m_runner.hideSpeedCounter();
        m_typing = false;
        setAreaState(shell(), false);
        const int mode = m_item.rec.mode;
        const Numbers n = numbersFor(mode, r.chars, r.elapsedMs, r.keystrokes, r.errors);
        const QString text = formatC(shell().str(mode == 1 ? 33 : 24), {n.gross, n.adjusted, n.accuracy});
        // Style 5: Start Over / End Practice. Practice is not recorded (spec 04 §13.2).
        shell().showMessage(text, {1275, 1148}, [this](int id) {
            if (id == 1275) {
                setPickerVisible(false);
                beginPractice();
            } else {
                endPractice();
            }
        });
    }

    Session &m_session;
    LessonRunner m_runner;
    LessonItem m_item;
    SpritePtr m_keyboard, m_board;
    QString m_prefix, m_text;
    std::vector<Entry> m_entries;
    bool m_inMain = true;
    bool m_typing = false;
    QString m_lastListText;
    bool m_lastListMain = true;
};

// ================================================================== Speed Test area
class SpeedTestArea : public Feature
{
public:
    explicit SpeedTestArea(Shell &s) : Feature(s), m_session(*s.session()), m_runner(s, *s.session(), this), m_panel(s) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setBackground(11026);
        setAreaState(sh, false);
        m_keyboard = drawKeyboardPicture(sh, m_session);
        m_runner.onEnd = [this](const LessonResult &r) { testEnded(r); };
        entryPanel();
    }

    void shutdown() override
    {
        m_runner.clear();
        m_panel.clear();
        shell().stage().remove(m_keyboard); // nothing of this screen may stay behind
        m_keyboard.reset();
    }


    void mouseMove(const QPoint &p) override { m_panel.mouseMove(p); }
    bool mousePress(const QPoint &p, Qt::MouseButton b) override { return b == Qt::LeftButton && m_panel.mousePress(p); }
    bool mouseRelease(const QPoint &p, Qt::MouseButton b) override { return b == Qt::LeftButton && m_panel.mouseRelease(p); }

    bool keyPress(QKeyEvent *e) override
    {
        if (!m_typing)
            return false;
        if (e->key() == Qt::Key_Escape) {
            pause();
            return true;
        }
        return m_runner.keyPress(e);
    }

    void pause() override
    {
        if (!m_typing)
            return;
        m_runner.pause(1147, 20, [this](int id) {
            if (id == 1275)
                beginTest(false);
            else if (id == 1147) {
                m_runner.clear();
                m_typing = false;
                leaveArea(shell());
            }
        });
    }

    void applicationActivated(bool active) override
    {
        if (!active)
            pause();
    }

private:
    void entryPanel()
    {
        Shell &sh = shell();
        // First visit of a run: STIntro01, later visits STIntro03.
        if (!sh.playVoiceOnce(QStringLiteral("STIntro"), QStringLiteral("STIntro01")))
            sh.playVoiceOnce(QStringLiteral("STReentry"), QStringLiteral("STIntro03"));
        m_panel.show(sh.str(63706), {{12176, QPoint(48, 144)}, {12179, QPoint(69, 182)}, {12178, QPoint(69, 220)}}, [this](int id) {
            m_panel.clear();
            if (id == 12176)
                beginTest(true);
            else if (id == 12179)
                customTest();
            else
                leaveArea(shell());
        });
    }

    // The custom-lesson chooser in speed-test mode (dialog 119, spec 04 §13.3).
    void customTest()
    {
        openCustomDialog(shell(), true, [this](const LessonRecord &r) {
            m_item = itembuilder::custom(m_session, r, false);
            m_item.windowType = 11;
            beginTest(false);
        }, [this]() { entryPanel(); });
    }

    void beginTest(bool fresh)
    {
        m_runner.clear();
        if (fresh) {
            // One length-weighted random paragraph of the age group's collection (spec 04 §13.3).
            const int age = m_session.user().user.ageGroup;
            const int list = age == 2 ? 9080 : age == 1 ? 9081 : 9082;
            TextGenerator gen([this](int id) { return m_session.lessonObject(id); }, m_session.rng());
            const QString raw = gen.entries(list, 1);
            m_item = itembuilder::speedTest(m_session, TextGenerator::postProcess(raw, false, false).text, QStringLiteral("Speed Test"));
        }
        // The keyboard strip follows the test's mode (the built-in test is always typing).
        shell().stage().remove(m_keyboard);
        m_keyboard = drawKeyboardPicture(shell(), m_session, m_item.rec.mode);
        LessonRunner::Options o;
        o.windowRect = kAreaWindow;
        o.pie = false;
        o.appMode = shell().appMode();
        o.errorLimit = 255;
        o.speedTick = true;
        m_typing = true;
        setAreaState(shell(), true);
        m_runner.begin(m_item, o);
    }

    void testEnded(const LessonResult &r)
    {
        Shell &sh = shell();
        // Speed test: no hands and a blank counter at the end panel (round 9b ST-E).
        m_runner.finishDisplay(true, false);
        m_runner.removeHands();
        m_runner.hideSpeedCounter();
        m_typing = false;
        setAreaState(sh, false);
        const Evaluation e = evaluateLesson(m_session, m_item, r); // recorded as kind 2
        m_session.save();
        const int ms = int(r.elapsedMs);
        const QString text = formatC(sh.str(17), {e.grossSpeed, e.adjustedSpeed, ms / 60000, (ms % 60000) / 1000});
        sh.playVoice(QStringLiteral("STCong0%1").arg(m_session.rng().range(1, 3)));
        m_lastAccuracy = accuracyPercent(r.keystrokes, r.errors);
        m_lastAdjusted = e.adjustedSpeed;
        showEnd(text);
    }

    void showEnd(const QString &text)
    {
        m_panel.show(text, {{7514, QPoint(25, 157)}, {7518, QPoint(70, 208)}}, [this, text](int id) {
            if (id == 7514) {
                printCertificate(shell(), false, m_lastAccuracy, m_lastAdjusted);
                return;
            }
            m_panel.clear();
            leaveArea(shell());
        });
    }

    Session &m_session;
    LessonRunner m_runner;
    MavisPanel m_panel;
    LessonItem m_item;
    SpritePtr m_keyboard;
    bool m_typing = false;
    int m_lastAccuracy = -1, m_lastAdjusted = -1;
};

// ================================================================== Keys & Fingers
class KeysNFingers : public Feature
{
public:
    explicit KeysNFingers(Shell &s) : Feature(s), m_session(*s.session()) {}

    void start() override
    {
        Shell &sh = shell();
        const int mode = m_session.mode();
        m_kind = keyboardKind(m_session);
        sh.setBackground(mode == 1 ? 11010 : 3161);
        const int overlay = mode == 1 ? 3251 : (m_kind == KeyMap::Natural ? 3252 : (mode == 0 ? 3250 : 3251));
        const Bitmap bm = sh.assets().mavis(overlay);
        if (!bm.isNull()) {
            m_overlay = makeBitmapSprite(bm, sh.stage().palette());
            m_overlay->pos = QPoint(0, 0);
            m_overlay->z = 5;
            m_overlay->passThrough = true;
            sh.stage().add(m_overlay);
        }
        m_guide = std::make_shared<Sprite>();
        m_guide->pos = m_box.topLeft();
        m_guide->z = 20;
        m_guide->passThrough = true;
        sh.stage().add(m_guide);

        auto make = [&](int id, const QPoint &p) {
            auto h = std::make_unique<AnimSprite>(sh.stage(), sh.assets().data(QStringLiteral("anim.res"), id), p, 15);
            h->setVisible(true);
            return h;
        };
        if (mode == 1) {
            m_right = make(2506, QPoint(286, 336));
        } else if (m_kind == KeyMap::Natural) {
            m_left = make(2507, QPoint(40, 315));
            m_right = make(2508, QPoint(213, 315));
        } else {
            m_left = make(2504, QPoint(109, 315));
            m_right = make(2505, QPoint(230, 315));
        }
        sh.setElement(QStringLiteral("IDC_PAUSE"), ButtonOp::Disable);
        sh.setElement(QStringLiteral("IDC_GOTO"), ButtonOp::Enable);
        sh.setElement(QStringLiteral("IDC_SETTNGS"), ButtonOp::Disable);
        if (!sh.onceKeySet(QStringLiteral("FingerPosition")))
            sh.setOnceKey(QStringLiteral("FingerPosition")), sh.playVoiceId(3330);
        drawGuide(QChar());
    }

    void shutdown() override
    {
        shell().stage().remove(m_overlay);
        shell().stage().remove(m_guide);
    }

    bool keyPress(QKeyEvent *e) override
    {
        if (e->key() == Qt::Key_Escape)
            return true; // no dialog
        QChar c;
        if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
            c = m_session.mode() == 1 ? QLatin1Char(' ') : QLatin1Char('\r');
        else if (e->key() == Qt::Key_Tab)
            c = QLatin1Char('\t');
        else if (e->key() == Qt::Key_Backspace)
            c = QChar(8);
        else if (!e->text().isEmpty() && e->text()[0].isPrint())
            c = e->text()[0];
        else
            return true;
        drawGuide(c);
        const KeyMap &map = KeyMap::get(m_kind);
        const int code = c.unicode();
        auto show = [](AnimSprite *h, int frame) {
            if (h)
                h->setFrame(frame >= 0 && frame < h->frameCount() ? frame : 0);
        };
        if (m_kind == KeyMap::Keypad) {
            show(m_right.get(), map.rightFrame(code));
        } else {
            show(m_left.get(), map.leftFrame(code));
            show(m_right.get(), map.rightFrame(code));
        }
        return true;
    }

    int helpStringAt(const QPoint &p) override { return p.y() < 309 ? 63670 : 63669; }

private:
    void drawGuide(QChar key)
    {
        Shell &sh = shell();
        if (key.isNull()) {
            // The white key-guide rectangle is there from the start.
            m_guide->image = QImage(m_box.size(), QImage::Format_ARGB32_Premultiplied);
            m_guide->image.fill(Qt::white);
            m_guide->source = m_guide->image.rect();
            m_guide->opaque = true;
            sh.stage().touch();
            return;
        }
        KeyGuideTexts t;
        t.list9005 = splitList(m_session.lessonObject(9005));
        t.str41258 = sh.str(41258);
        t.str15 = sh.str(15);
        t.str16 = sh.str(16);
        t.str59 = sh.str(59);
        t.str60 = sh.str(60);
        t.str61 = sh.str(61);
        t.str62 = sh.str(62);
        t.str41253 = sh.str(41253);
        t.str41254 = sh.str(41254);
        m_guide->image = renderKeyGuide(t, key, true, false, m_kind, m_box.size(), 0);
        m_guide->source = m_guide->image.rect();
        sh.stage().touch();
    }

    Session &m_session;
    KeyMap::Kind m_kind = KeyMap::Standard;
    QRect m_box = QRect(108, 173, 427, 58);
    SpritePtr m_overlay, m_guide;
    std::unique_ptr<AnimSprite> m_left, m_right;
};

} // namespace

Feature *createPracticeArea(Shell &shell) { return new PracticeArea(shell); }
Feature *createSpeedTestArea(Shell &shell) { return new SpeedTestArea(shell); }
Feature *createKeysNFingers(Shell &shell) { return new KeysNFingers(shell); }

} // namespace qe
