// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QList>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>

namespace qe {

// One BUTTON line with the POPUP and TIP lines that follow it (spec 03 §5.3).
struct ButtonDef {
    QString name;
    int bitmapId = -1;      // ctrl.res bitmap id; -1 when the token was a file name
    QString bitmapFile;
    QSize size;             // BUTTON gives width,height first, then x,y
    QPoint pos;
    bool highlight = false; // YES_HIGHLIGHT
    QString action;
    bool hidden = false;    // HIDE

    bool hasPopup = false;
    int popupBitmap = -1;
    QSize popupSize;        // POPUP: w,h then x,y
    QPoint popupPos;

    QString tipName;        // TIP "clip" (a sound.res name)
    int tipId = -1;         // RES_TIP id
};

struct MenuItemDef {
    QString name;
    int bitmapId = -1;
    QSize size;             // MENUITEM gives only w,h
    QString action;
};

struct SubMenuDef {
    QString name;
    int bitmapId = -1;
    QPoint pos;             // SUBMENU gives x,y then w,h
    QSize size;
    QString action;
    QList<MenuItemDef> items;
};

struct MenuDef {
    QString name;
    QString barName;
    int barBitmap = -1;
    QPoint barPos;
    QList<SubMenuDef> subMenus;
    bool hasTitleBar = false;
    QString titleName;
    int titleBitmap = -1;
    QPoint titlePos;
    QList<ButtonDef> titleButtons;
};

// One line of a CONTROLS section.
struct ControlDef {
    enum class Kind { Button, RadioButton, ListBox, Text, Edit };
    Kind kind = Kind::Button;
    int id = 0;             // the control id, which is also the bitmap id of a button
    ButtonDef button;       // Button and RadioButton: the parsed arguments
    QRect rect;             // ListBox, Text, Edit: x,y then w,h
    bool sorted = false;    // ListBox: SORT
};

struct HelpSpec {
    bool present = false;   // a HELP line exists
    int stringId = 0;       // STRINGTABLE id of the help text; <= 0: leave unchanged
    int bitmap = 0;         // help board bitmap; missing or <= 0: the default board
};

struct VoiceOver {
    bool present = false;
    QString clip;           // VOICEOVER "name"
    int clipId = -1;        // VOICEOVER_RES id
    bool every = false;     // EVERY (FIRST otherwise)
};

// A parsed `.fsc` screen script: SCREEN, EXTENSION, TRANSITION or MENU.
struct ScreenScript {
    enum class Type { Screen, Extension, Transition, Menu };
    Type type = Type::Screen;
    QString name;           // the script's own name, e.g. LOGIN

    HelpSpec help;
    bool hasMavisBoard = false;
    int mavisBoard = 0;     // MAVSAYSBKG bitmap; missing or <= 0: the default board

    // SCREEN
    int backgroundId = -1;
    QString backgroundFile;
    QString menuScript;     // also EXTENSION
    VoiceOver voiceOver;
    QList<ButtonDef> buttons;
    QString extension;      // trailing EXTENSION line: a script name or a feature name

    // EXTENSION
    QString feature;
    bool fullScreen = false;
    bool hasControls = false;
    QList<ControlDef> controls;

    // TRANSITION
    QString smacker;
    QString flic;
    bool waveFromDisk = false;
    QString wave;
    bool waveLoop = false;
    QString result;

    // MENU
    MenuDef menu;

    // Parsing bookkeeping.
    bool ok = false;
    QString error;
    QStringList unparsedLines; // lines left after the parser stopped (out-of-order keywords)
};

// Parse the text of a script (Windows line endings). An empty line ends the
// script, keywords are case-sensitive and sections come in a fixed order; a line
// that is not the keyword an optional section expects is pushed back for the next
// section (spec 03 §5.2). Never throws; on a script the original would also
// refuse, `ok` is false and `error` says why.
ScreenScript parseScreenScript(const QString &text);

// The name under which a script file name lives in scripts.res: the file name
// without directory and extension ("mvClsRm.fsc" -> "mvClsRm"; lookups are
// case-insensitive).
QString scriptObjectName(const QString &fileName);

} // namespace qe
