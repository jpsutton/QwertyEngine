// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "features/LessonRunner.h"
#include "features/Registration.h"
#include "lessons/ItemBuilder.h"
#include "res/FileUtil.h"
#include "session/Session.h"
#include "shell/Shell.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace testutil;
using namespace qe;

namespace {

void writeFile(const QString &path, const QByteArray &data)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

QByteArray script(const QString &text)
{
    return text.toLatin1();
}

// A small synthetic installation: every container exists, a few have content.
void makeInstall(const QString &dir)
{
    std::vector<TrcObject> mavis, ctrl, sound, scripts;
    auto bmp = [](std::vector<TrcObject> &c, int id, const QImage &img) {
        c.push_back({0, QString(), id, makeDib(img), 3});
    };
    bmp(mavis, 11022, indexedPicture(640, 480, 1));
    bmp(mavis, 3160, indexedPicture(640, 20, 1));
    bmp(mavis, 12159, indexedPicture(640, 20, 1));
    bmp(mavis, 13100, indexedPicture(415, 265, 1));
    bmp(mavis, 13107, indexedPicture(415, 265, 1));
    bmp(mavis, 3023, indexedPicture(335, 313, 1));
    bmp(ctrl, 1152, stripPicture(100, 40));
    bmp(ctrl, 1290, stripPicture(60, 20));
    bmp(ctrl, 12017, stripPicture(100, 20));
    bmp(ctrl, 12018, stripPicture(100, 20));
    bmp(ctrl, 12021, stripPicture(134, 20));
    bmp(ctrl, 1, stripPicture(66, 22));
    bmp(ctrl, 2, stripPicture(90, 22));
    bmp(ctrl, 6, stripPicture(74, 22));
    bmp(ctrl, 7, stripPicture(74, 22));
    for (int id : {3600, 3601, 3602})
        sound.push_back({6, QString(), id, silentWav(2000), 0});
    sound.push_back({6, QStringLiteral("Roghw01"), -1, silentWav(22050 * 3), 0});

    auto add = [&](const QString &name, const QString &text) {
        scripts.push_back({1, name, -1, script(text), 0});
    };
    add(QStringLiteral("MVTEST"),
        QStringLiteral("SCREEN TEST\r\nHELP 100 13107\r\nBACKGROUND 11022\r\nMENU \"mvMenu.fsc\"\r\n"
                       "BUTTON IDC_A 1152 100,40 20,100 YES_HIGHLIGHT mvOther.fsc\r\n"
                       "POPUP 1290 60,20 150,100\r\nTIP \"Roghw01\"\r\n"
                       "BUTTON IDC_B 1152 100,40 300,100 NO_HIGHLIGHT mvOther.fsc\r\n"
                       "BUTTON IDC_C 1152 100,40 20,200 YES_HIGHLIGHT PAUSE\r\n"));
    add(QStringLiteral("MVOTHER"), QStringLiteral("SCREEN OTHER\r\nBACKGROUND 11022\r\n"));
    add(QStringLiteral("MVMENU"),
        QStringLiteral("MENU MAINMENU\r\nMENUBAR MBAR 3160 0,460\r\n"
                       "SUBMENU IDC_GOTO 12017 0,460 104,20 POPUP\r\n"
                       "MENUITEM IDC_X 12018 100,20 \"mvOther.fsc\"\r\n"
                       "MENUITEM IDC_Y 12021 134,20 \"mvTest.fsc\"\r\n"
                       "TITLEBAR TBAR 12159 0,0\r\n"));
    add(QStringLiteral("MVEXT"),
        QStringLiteral("EXTENSION EXT\r\nFEATURE TestFeat\r\nSIZE FULLSCREEN\r\nCONTROLS\r\n"
                       "BUTTON 1152 0 100,40 5,5 YES_HIGHLIGHT x\r\n"));
    add(QStringLiteral("MVEXTSCR"),
        QStringLiteral("SCREEN EXTSCR\r\nBACKGROUND 11022\r\nBUTTON IDC_D 1152 100,40 20,100 YES_HIGHLIGHT mvExt.fsc\r\n"));

    const QStringList names = ResourceManager::containerNames();
    for (const QString &name : names) {
        std::vector<TrcObject> objects;
        if (name == QLatin1String("mavis.res"))
            objects = mavis;
        else if (name == QLatin1String("ctrl.res"))
            objects = ctrl;
        else if (name == QLatin1String("sound.res"))
            objects = sound;
        else if (name == QLatin1String("scripts.res"))
            objects = scripts;
        writeFile(QDir(dir).filePath(name), buildTrc(objects));
    }
}

class TestFeature : public Feature
{
public:
    using Feature::Feature;
    void start() override { started = true; }
    void shutdown() override { shut = true; }
    QString controlClicked(int id) override
    {
        clicked = id;
        return QString();
    }
    void pause() override { ++pauses; }
    bool started = false, shut = false;
    int clicked = -1;
    int pauses = 0;
};

} // namespace

class TestShell : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    GameInstall m_install;
    AudioEngine m_audio;
    std::unique_ptr<Shell> m_shell;
    qint64 m_time = 0;
    TestFeature *m_lastFeature = nullptr;

    int frameAt(const QPoint &p) const
    {
        const SpritePtr s = m_shell->stage().hitTest(p);
        return s ? s->source.top() / qMax(1, s->source.height()) : -1;
    }

    bool visibleSpriteAt(const QPoint &p) const
    {
        for (const SpritePtr &s : m_shell->stage().sprites()) {
            if (s->pos == p && s->visible)
                return true;
        }
        return false;
    }

    void click(const QPoint &p)
    {
        m_shell->mouseMove(p);
        m_shell->mousePress(p, Qt::LeftButton);
        m_shell->mouseRelease(p, Qt::LeftButton);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        makeInstall(m_dir.path());
        QString err;
        m_install.setUserDir(m_dir.filePath("users"));
        QVERIFY2(m_install.open(m_dir.path(), &err), qPrintable(err));
        QVERIFY(m_audio.open(true));
    }

    void init()
    {
        m_time = 0;
        m_shell = std::make_unique<Shell>(m_install, m_audio);
        m_shell->setClock([this] { return m_time; });
        m_shell->registerFeature(QStringLiteral("TestFeat"), [this](Shell &s) {
            m_lastFeature = new TestFeature(s);
            return m_lastFeature;
        });
        m_lastFeature = nullptr;
    }

    void loadsAScreenFromItsScript()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        QCOMPARE(m_shell->screenName(), QStringLiteral("TEST"));
        QCOMPARE(m_shell->helpTextId(), 100);
        QCOMPARE(m_shell->stage().palette()[1], qRgb(255, 255, 255)); // the background's palette
        QVERIFY(m_shell->elementEnabled(QStringLiteral("IDC_A")));
        QVERIFY(m_shell->elementEnabled(QStringLiteral("IDC_GOTO")));
        QVERIFY(!m_shell->elementEnabled(QStringLiteral("NO_SUCH_NAME"))); // unknown names are ignored
        QCOMPARE(frameAt(QPoint(30, 110)), 0);
    }

    void aMissingScriptIsReported()
    {
        m_shell->navigate(QStringLiteral("mvNothing.fsc"));
        QVERIFY(m_shell->dialogOpen()); // "Cannot continue to the next screen"
    }

    void highlightButtonsChangeFrameOnHover()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->mouseMove(QPoint(30, 110));
        QCOMPARE(frameAt(QPoint(30, 110)), 1);
        m_shell->mousePress(QPoint(30, 110), Qt::LeftButton);
        QCOMPARE(frameAt(QPoint(30, 110)), 2);
        m_shell->mouseMove(QPoint(500, 300));
        QCOMPARE(frameAt(QPoint(30, 110)), 0);
        // NO_HIGHLIGHT: the frame never changes.
        m_shell->mouseMove(QPoint(310, 110));
        QCOMPARE(frameAt(QPoint(310, 110)), 0);
    }

    void clickingNavigatesAndRecordsHistory()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        click(QPoint(30, 110));
        QCOMPARE(m_shell->screenName(), QStringLiteral("OTHER"));
        QCOMPARE(m_shell->history(), QStringList{QStringLiteral("mvOther.fsc")});
    }

    void aReleaseOutsideTheButtonDoesNothing()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->mouseMove(QPoint(30, 110));
        m_shell->mousePress(QPoint(30, 110), Qt::LeftButton);
        m_shell->mouseMove(QPoint(500, 300));
        m_shell->mouseRelease(QPoint(500, 300), Qt::LeftButton);
        QCOMPARE(m_shell->screenName(), QStringLiteral("TEST"));
    }

    void disabledButtonsIgnoreInput()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->setElement(QStringLiteral("IDC_A"), ButtonOp::Disable);
        QCOMPARE(frameAt(QPoint(30, 110)), 3);
        click(QPoint(30, 110));
        QCOMPARE(m_shell->screenName(), QStringLiteral("TEST"));
        QCOMPARE(frameAt(QPoint(30, 110)), 3);
        m_shell->setElement(QStringLiteral("IDC_A"), ButtonOp::Enable);
        QCOMPARE(frameAt(QPoint(30, 110)), 0);
    }

    void hidingAndHighlightingByName()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->setElement(QStringLiteral("IDC_A"), ButtonOp::Hide);
        QCOMPARE(frameAt(QPoint(30, 110)), 0); // nothing hit: only the background (frame 0 of itself)
        QVERIFY(!m_shell->elementVisible(QStringLiteral("IDC_A")));
        m_shell->setElement(QStringLiteral("IDC_A"), ButtonOp::Show);
        m_shell->setElement(QStringLiteral("IDC_A"), ButtonOp::Highlight);
        QCOMPARE(frameAt(QPoint(30, 110)), 1);
        QVERIFY(visibleSpriteAt(QPoint(150, 100))); // the popup label shows too
        m_shell->setElement(QStringLiteral("IDC_A"), ButtonOp::Enable);
        QCOMPARE(frameAt(QPoint(30, 110)), 0);
        QVERIFY(!visibleSpriteAt(QPoint(150, 100)));
    }

    void popupAfterOneSecondAndTipAfterTwo()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_time = 10;
        m_shell->mouseMove(QPoint(30, 110));
        m_time = 10 + 500;
        m_shell->hoverTick();
        QVERIFY(!visibleSpriteAt(QPoint(150, 100)));
        m_time = 10 + 1000; // not strictly more than one second yet
        m_shell->hoverTick();
        QVERIFY(!visibleSpriteAt(QPoint(150, 100)));
        m_time = 10 + 1500;
        m_shell->hoverTick();
        QVERIFY(visibleSpriteAt(QPoint(150, 100)));
        QVERIFY(!m_audio.voicePlaying());
        m_time = 10 + 2000;
        m_shell->hoverTick();
        QVERIFY(m_audio.voicePlaying()); // the tip clip
        // Leaving hides the popup but does not stop the voice.
        m_shell->mouseMove(QPoint(500, 300));
        QVERIFY(!visibleSpriteAt(QPoint(150, 100)));
        QVERIFY(m_audio.voicePlaying());
        // Pressing the left button fades the voice out.
        m_shell->mousePress(QPoint(500, 300), Qt::LeftButton);
        m_shell->mouseRelease(QPoint(500, 300), Qt::LeftButton);
    }

    void tipsStaySilentWithVoiceOff()
    {
        m_shell->prefs().voice = false;
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_audio.stopVoice(0);
        m_time = 0;
        m_shell->mouseMove(QPoint(30, 110));
        m_time = 2500;
        m_shell->hoverTick();
        QVERIFY(!m_audio.voicePlaying());
        m_shell->prefs().voice = true;
    }

    void menusOpenUpwardsAndRunTheirItems()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        const QPoint title(30, 470);
        m_shell->mouseMove(title);
        m_shell->mousePress(title, Qt::LeftButton);
        // Items stack upwards from the bar; the first one shows at once.
        QVERIFY(visibleSpriteAt(QPoint(0, 440)));
        QTest::qWait(150); // the rest are revealed on a timer
        QVERIFY(visibleSpriteAt(QPoint(15, 420))); // wider item: centred, x clamped to 15
        m_shell->mouseMove(QPoint(50, 450));
        m_shell->mouseRelease(QPoint(50, 450), Qt::LeftButton);
        QCOMPARE(m_shell->screenName(), QStringLiteral("OTHER"));
        QCOMPARE(m_shell->history(), QStringList{QStringLiteral("mvOther.fsc")});
    }

    void anOpenMenuStaysOpenOverTheScriptBackground()
    {
        // The script's BACKGROUND picture is a non-button stage object: moving over it changes nothing
        // (spec 03 §8.4, round-8 report MN1).
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->mouseMove(QPoint(30, 470));
        m_shell->mousePress(QPoint(30, 470), Qt::LeftButton);
        QTest::qWait(100);
        QVERIFY(visibleSpriteAt(QPoint(0, 440)));
        m_shell->mouseMove(QPoint(400, 200));
        QVERIFY(visibleSpriteAt(QPoint(0, 440)));
    }

    void pauseActionReachesTheFeature()
    {
        m_shell->navigate(QStringLiteral("mvExtScr.fsc"));
        m_shell->navigate(QStringLiteral("mvExt.fsc"));
        QVERIFY(m_lastFeature);
        m_shell->navigate(QStringLiteral("PAUSE"));
        QCOMPARE(m_lastFeature->pauses, 1);
    }

    void aFullScreenExtensionReplacesTheScreenAndRoutesControlClicks()
    {
        m_shell->navigate(QStringLiteral("mvExtScr.fsc"));
        m_shell->navigate(QStringLiteral("mvExt.fsc"));
        QVERIFY(m_lastFeature && m_lastFeature->started);
        QVERIFY(!m_shell->elementEnabled(QStringLiteral("IDC_D"))); // the screen's buttons are gone
        QVERIFY(m_shell->controlEnabled(1152));
        click(QPoint(10, 10));
        QCOMPARE(m_lastFeature->clicked, 1152);
        TestFeature *feature = m_lastFeature;
        m_shell->navigate(QStringLiteral("mvTest.fsc")); // leaving the screen destroys the feature
        QCOMPARE(m_shell->feature(), nullptr);
        (void)feature;
    }

    void mavisSaysBoxesLayOutAndReturnTheButtonId()
    {
        int result = 0;
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->showMessage(QStringLiteral("Hello"), {6, 7, 2}, [&](int id) { result = id; });
        QVERIFY(m_shell->dialogOpen());
        // Board 13100 is 415x265, origin (113,108). Row A is (9,209)-(407,258): three
        // buttons of 74, 74 and 90 px share it with four equal gaps of 40.
        // Yes (6) starts at x = 113 + 9 + 40 = 162, y = 108 + 209 + (49 - 22)/2 = 330.
        click(QPoint(162 + 10, 330 + 5));
        QVERIFY(!m_shell->dialogOpen());
        QCOMPARE(result, 6);
    }

    void aDialogOpenedOverAnotherStacksAndTheFirstSurvives()
    {
        int first = 0, second = 0;
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->showMessage(QStringLiteral("Under"), {6, 7}, [&](int id) { first = id; });
        m_shell->showMessage(QStringLiteral("Over"), {6, 7}, [&](int id) { second = id; });
        QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        m_shell->keyPress(&esc); // closes the top box only
        QCOMPARE(second, 2);
        QCOMPARE(first, 0);
        QVERIFY(m_shell->dialogOpen());
        m_shell->keyPress(&esc);
        QCOMPARE(first, 2);
        QVERIFY(!m_shell->dialogOpen());
        m_shell->idle(); // the closed dialogs are destroyed here
    }

    void typingInTheRegistrationNameEditSurvivesTheFirstKey()
    {
        // Regression (round 5, X1): the first key replaced the placeholder by swapping the edit's own
        // change callback from inside that callback, which destroyed the running closure.
        Session session(m_install);
        m_shell->setSession(&session);
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        qe::runRegistration(*m_shell, [](bool) {});
        QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
        m_shell->keyPress(&enter); // to the name page, if the first page is complete
        for (const char *t : {"a", "b", "c"}) {
            QKeyEvent key(QEvent::KeyPress, t[0] - 'a' + Qt::Key_A, Qt::NoModifier, QString::fromLatin1(t));
            m_shell->keyPress(&key);
        }
        QVERIFY(m_shell->dialogOpen());
        m_shell->idle();
        m_shell.reset();
    }

    void aLessonRunnerAcceptsTypedKeys()
    {
        // Regression (round 9 blocker): a brace slip in the key handler dropped every key.
        Session session(m_install);
        m_shell->setSession(&session);
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        LessonRunner runner(*m_shell, session);
        LessonItem item;
        item.windowType = 3;
        item.rec.mode = 0;
        item.rec.text = QStringLiteral("abc");
        LessonRunner::Options o;
        runner.begin(item, o);
        for (const char *t : {"a", "b"}) {
            QKeyEvent key(QEvent::KeyPress, t[0] - 'a' + Qt::Key_A, Qt::NoModifier, QString::fromLatin1(t));
            QVERIFY(runner.keyPress(&key));
        }
        QCOMPARE(int(runner.typing().position()), 2);
        QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier);
        runner.keyPress(&tab); // swallowed, must not break the next key
        QKeyEvent c(QEvent::KeyPress, Qt::Key_C, Qt::NoModifier, QStringLiteral("c"));
        runner.keyPress(&c);
        QVERIFY(runner.typing().position() >= 3 || !runner.running());
        runner.clear();
        m_shell.reset();
    }

    void escapeClosesAMessageBoxWithResultTwo()
    {
        int result = 0;
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->showMessage(QStringLiteral("Hi"), {6, 7}, [&](int id) { result = id; });
        QKeyEvent esc(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        m_shell->keyPress(&esc);
        QCOMPARE(result, 2);
        QVERIFY(!m_shell->dialogOpen());
    }

    void modalDialogsBlockTheScreen()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->showMessage(QStringLiteral("Hi"), {1});
        click(QPoint(30, 110)); // lands on the dialog's board, not the button underneath
        QCOMPARE(m_shell->screenName(), QStringLiteral("TEST"));
    }

    void rightClickShowsHelp()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        const QPoint p(400, 300); // empty background: the screen help
        m_shell->mouseMove(p);
        m_shell->mousePress(p, Qt::RightButton);
        m_shell->mouseRelease(p, Qt::RightButton);
        QVERIFY(m_shell->dialogOpen());
    }

    void helpModeShowsHelpInsteadOfActing()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_time = 1000;
        m_shell->toggleHelpMode();
        QVERIFY(m_shell->helpMode());
        m_time = 1200;
        click(QPoint(30, 110));
        QVERIFY(m_shell->dialogOpen());
        QCOMPARE(m_shell->screenName(), QStringLiteral("TEST"));
        QVERIFY(!m_shell->helpMode());
    }

    void historyKeepsSevenAndSkipsExcludedActions()
    {
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        for (int i = 0; i < 9; ++i) {
            m_shell->navigate(QStringLiteral("mvTest.fsc"));
            click(QPoint(30, 110));
            m_shell->navigate(QStringLiteral("mvTest.fsc"));
        }
        QCOMPARE(m_shell->history().size(), 7);
        const int before = int(m_shell->history().size());
        click(QPoint(30, 210)); // PAUSE is never recorded
        QCOMPARE(m_shell->history().size(), before);
    }

    void transitionsFinishWhenTheMovieCannotPlay()
    {
        // No movie player is set, so a transition counts as finished at once.
        QTemporaryDir extra;
        m_shell->navigate(QStringLiteral("mvTest.fsc"));
        m_shell->idle();
        QCOMPARE(m_shell->screenName(), QStringLiteral("TEST"));
    }
};

QTEST_MAIN(TestShell)
#include "tst_shell.moc"
