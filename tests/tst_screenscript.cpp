// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/ScreenScript.h"

#include <QTest>

using namespace qe;

class TestScreenScript : public QObject
{
    Q_OBJECT

private slots:
    void parsesAScreenWithButtonsPopupsAndTips()
    {
        const QString text = QStringLiteral(
            "SCREEN MAIN\r\n"
            "HELP 63530 13105\r\n"
            "MAVSAYSBKG 13102\r\n"
            "BACKGROUND 11022\r\n"
            "MENU \"mvMnMen.fsc\"\r\n"
            "VOICEOVER \"Inprw01\" FIRST\r\n"
            "BUTTON IDC_MAVIS_BUTTON 1152 128,173 117,170 YES_HIGHLIGHT PlayWave\r\n"
            "POPUP 1290 124,20 418,109\r\n"
            "TIP \"Roghw01\"\r\n"
            "BUTTON IDC_LESSON_AREA 12015 100,90 10,20 NO_HIGHLIGHT \"mvLesson.fsc\" HIDE // trailing comment\r\n"
            "EXTENSION \"mvIntro.fsc\"\r\n"
            "\r\n");
        const ScreenScript s = parseScreenScript(text);
        QVERIFY2(s.ok, qPrintable(s.error));
        QCOMPARE(s.type, ScreenScript::Type::Screen);
        QCOMPARE(s.name, QStringLiteral("MAIN"));
        QVERIFY(s.help.present);
        QCOMPARE(s.help.stringId, 63530);
        QCOMPARE(s.help.bitmap, 13105);
        QVERIFY(s.hasMavisBoard);
        QCOMPARE(s.mavisBoard, 13102);
        QCOMPARE(s.backgroundId, 11022);
        QCOMPARE(s.menuScript, QStringLiteral("mvMnMen.fsc"));
        QVERIFY(s.voiceOver.present);
        QCOMPARE(s.voiceOver.clip, QStringLiteral("Inprw01"));
        QVERIFY(!s.voiceOver.every);
        QCOMPARE(s.buttons.size(), 2);

        const ButtonDef &mavis = s.buttons[0];
        QCOMPARE(mavis.name, QStringLiteral("IDC_MAVIS_BUTTON"));
        QCOMPARE(mavis.bitmapId, 1152);
        QCOMPARE(mavis.size, QSize(128, 173));   // width,height first
        QCOMPARE(mavis.pos, QPoint(117, 170));   // then x,y
        QVERIFY(mavis.highlight);
        QCOMPARE(mavis.action, QStringLiteral("PlayWave"));
        QVERIFY(mavis.hasPopup);
        QCOMPARE(mavis.popupBitmap, 1290);
        QCOMPARE(mavis.popupSize, QSize(124, 20));
        QCOMPARE(mavis.popupPos, QPoint(418, 109));
        QCOMPARE(mavis.tipName, QStringLiteral("Roghw01"));
        QVERIFY(!mavis.hidden);

        const ButtonDef &lesson = s.buttons[1];
        QVERIFY(!lesson.highlight);
        QCOMPARE(lesson.action, QStringLiteral("mvLesson.fsc"));
        QVERIFY(lesson.hidden);
        QVERIFY(!lesson.hasPopup);
        QCOMPARE(s.extension, QStringLiteral("mvIntro.fsc"));
        QVERIFY(s.unparsedLines.isEmpty());
    }

    void buttonsMayHaveNoAction()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral("SCREEN X\r\nBUTTON A 5 10,10 0,0 NO_HIGHLIGHT\r\nBUTTON B 6 10,10 0,0 YES_HIGHLIGHT HIDE\r\n"));
        QVERIFY2(s.ok, qPrintable(s.error));
        QCOMPARE(s.buttons.size(), 2);
        QVERIFY(s.buttons[0].action.isEmpty());
        // Positional: a lone HIDE is taken as the action name, with default visibility.
        QCOMPARE(s.buttons[1].action, QStringLiteral("HIDE"));
        QVERIFY(!s.buttons[1].hidden);
    }

    void aButtonWithoutAHighlightWordFails()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral("SCREEN X\r\nBUTTON A 5 10,10 0,0 MAYBE go\r\n"));
        QVERIFY(!s.ok);
        QVERIFY(s.error.contains(QStringLiteral("HIGHLIGHT")));
    }

    void anEmptyLineEndsTheScript()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral("SCREEN X\r\nBACKGROUND 5\r\n\r\nBUTTON A 5 10,10 0,0 NO_HIGHLIGHT\r\n"));
        QVERIFY(s.ok);
        QVERIFY(s.buttons.isEmpty());
    }

    void keywordsOutOfOrderEndParsingSilently()
    {
        // BACKGROUND after BUTTON is not recognised; the parser stops there.
        const ScreenScript s = parseScreenScript(QStringLiteral(
            "SCREEN X\r\nBUTTON A 5 10,10 0,0 NO_HIGHLIGHT go\r\nBACKGROUND 7\r\n"));
        QVERIFY(s.ok);
        QCOMPARE(s.backgroundId, -1);
        QCOMPARE(s.unparsedLines, QStringList{QStringLiteral("BACKGROUND 7")});
    }

    void backgroundMayBeAFile()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral("SCREEN X\r\nBACKGROUND \"pic.bmp\"\r\n"));
        QVERIFY(s.ok);
        QCOMPARE(s.backgroundFile, QStringLiteral("pic.bmp"));
        QCOMPARE(s.backgroundId, -1);
    }

    void parsesAnExtensionWithControls()
    {
        const QString text = QStringLiteral(
            "EXTENSION LESSON\r\n"
            "HELP 0\r\n"
            "FEATURE LapTop\r\n"
            "SIZE FULLSCREEN\r\n"
            "MENU \"mvMnMen.fsc\"\r\n"
            "CONTROLS\r\n"
            "BUTTON 12031 0 39,25 400,394 YES_HIGHLIGHT startlesson\r\n"
            "RADIOBUTTON 12172 0 20,20 30,40 NO_HIGHLIGHT x HIDE\r\n"
            "LISTBOX 1175 COLOR 255,255,255 187,88 249,104 SORT\r\n"
            "TEXT 1174 10,20 100,30\r\n"
            "EDIT 1007 COLOR 0,0,0 1,2 3,4 UNSORTED\r\n");
        const ScreenScript s = parseScreenScript(text);
        QVERIFY2(s.ok, qPrintable(s.error));
        QCOMPARE(s.type, ScreenScript::Type::Extension);
        QCOMPARE(s.feature, QStringLiteral("LapTop"));
        QVERIFY(s.fullScreen);
        QVERIFY(s.hasControls);
        QCOMPARE(s.controls.size(), 5);
        QCOMPARE(s.controls[0].kind, ControlDef::Kind::Button);
        QCOMPARE(s.controls[0].id, 12031);
        QCOMPARE(s.controls[0].button.size, QSize(39, 25));
        QCOMPARE(s.controls[0].button.pos, QPoint(400, 394));
        QCOMPARE(s.controls[1].kind, ControlDef::Kind::RadioButton);
        QVERIFY(s.controls[1].button.hidden);
        QCOMPARE(s.controls[2].kind, ControlDef::Kind::ListBox);
        QCOMPARE(s.controls[2].rect, QRect(187, 88, 249, 104)); // x,y then w,h
        QVERIFY(s.controls[2].sorted);
        QCOMPARE(s.controls[3].rect, QRect(10, 20, 100, 30));
        QCOMPARE(s.controls[4].kind, ControlDef::Kind::Edit);
        QVERIFY(!s.controls[4].sorted);
    }

    void partScreenIsTheDefault()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral("EXTENSION E\r\nFEATURE Main\r\nSIZE PARTSCREEN\r\n"));
        QVERIFY(s.ok);
        QVERIFY(!s.fullScreen);
        QVERIFY(!s.hasControls);
    }

    void parsesATransition()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral(
            "TRANSITION INTRO\r\nSMACKER \"Logo.smk\" NORMAL\r\nWAVE FROMDISK \"x\" LOOP\r\nRESULT \"mvTitle.fsc\"\r\n"));
        QVERIFY2(s.ok, qPrintable(s.error));
        QCOMPARE(s.type, ScreenScript::Type::Transition);
        QCOMPARE(s.smacker, QStringLiteral("Logo.smk"));
        QVERIFY(s.waveFromDisk);
        QVERIFY(s.waveLoop);
        QCOMPARE(s.result, QStringLiteral("mvTitle.fsc"));
    }

    void parsesAMenu()
    {
        const ScreenScript s = parseScreenScript(QStringLiteral(
            "MENU MAINMENU\r\n"
            "MENUBAR MBAR 3160 0,460\r\n"
            "SUBMENU IDC_GOTO 12017 0,460 104,20 POPUP\r\n"
            "MENUITEM IDC_TOCLSRM 12018 100,20 \"mvClsRm.fsc\"\r\n"
            "MENUITEM IDC_TOGAMES 12021 100,20 \"mvGmHl.fsc\"\r\n"
            "SUBMENU IDC_PAUSE 1277 300,460 100,20 PAUSE\r\n"
            "TITLEBAR TBAR 12159 0,0\r\n"
            "BUTTON IDC_MINIMIZE 1057 13,13 600,2 YES_HIGHLIGHT MINIMIZE\r\n"));
        QVERIFY2(s.ok, qPrintable(s.error));
        QCOMPARE(s.type, ScreenScript::Type::Menu);
        QCOMPARE(s.menu.barBitmap, 3160);
        QCOMPARE(s.menu.barPos, QPoint(0, 460));
        QCOMPARE(s.menu.subMenus.size(), 2);
        QCOMPARE(s.menu.subMenus[0].pos, QPoint(0, 460));   // x,y then w,h
        QCOMPARE(s.menu.subMenus[0].size, QSize(104, 20));
        QCOMPARE(s.menu.subMenus[0].items.size(), 2);
        QCOMPARE(s.menu.subMenus[0].items[1].action, QStringLiteral("mvGmHl.fsc"));
        QCOMPARE(s.menu.subMenus[0].items[0].size, QSize(100, 20));
        QVERIFY(s.menu.subMenus[1].items.isEmpty());        // PAUSE is a plain button
        QVERIFY(s.menu.hasTitleBar);
        QCOMPARE(s.menu.titleButtons.size(), 1);
        QCOMPARE(s.menu.titleButtons[0].action, QStringLiteral("MINIMIZE"));
    }

    void rejectsUnknownAndUnsupportedTypes()
    {
        QVERIFY(!parseScreenScript(QStringLiteral("DIALOG X\r\n")).ok);
        QVERIFY(!parseScreenScript(QStringLiteral("WHAT X\r\n")).ok);
        QVERIFY(!parseScreenScript(QString()).ok);
        QVERIFY(!parseScreenScript(QStringLiteral("EXTENSION X\r\nSIZE FULLSCREEN\r\n")).ok); // no FEATURE
    }

    void namesScriptObjectsByFileName()
    {
        QCOMPARE(scriptObjectName(QStringLiteral("mvClsRm.fsc")), QStringLiteral("mvClsRm"));
        QCOMPARE(scriptObjectName(QStringLiteral("C:\\x\\MvGmHl.FSC")), QStringLiteral("MvGmHl"));
        QCOMPARE(scriptObjectName(QStringLiteral("noext")), QStringLiteral("noext"));
    }
};

QTEST_GUILESS_MAIN(TestScreenScript)
#include "tst_screenscript.moc"
