// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Sprite.h"
#include "shell/Controls.h"

#include <QFont>
#include <QKeyEvent>
#include <QPoint>
#include <QRect>
#include <QString>

#include <functional>
#include <memory>
#include <vector>

namespace qe {

class Shell;

// A modal dialog: while one is open the shell routes all input to it and leaves
// the screen underneath alone (spec 03 §9).
class Dialog
{
public:
    explicit Dialog(Shell &shell) : m_shell(shell) {}
    virtual ~Dialog() = default;

    virtual void mouseMove(const QPoint &) {}
    virtual void mousePress(const QPoint &, Qt::MouseButton) {}
    virtual void mouseRelease(const QPoint &, Qt::MouseButton) {}
    virtual void keyPress(QKeyEvent *) {}
    // Remove everything the dialog put on the stage.
    virtual void remove() {}
    // The application was deactivated while the dialog is open.
    virtual void applicationActivated(bool) {}
    // A modal box opened over this dialog took the keyboard focus (spec 03 §9.4).
    virtual void loseFocus() {}

protected:
    Shell &shell() const { return m_shell; }

private:
    Shell &m_shell;
};

// A dialog whose board is a bitmap of `mavis.res`, centred on the 640x480 stage,
// with four-frame bitmap buttons from `ctrl.res` and text areas (spec 03 §9.1).
// Buttons have standard ids: OK = 1, Cancel = 2, Yes = 6, No = 7.
class GraphicDialog : public Dialog
{
public:
    GraphicDialog(Shell &shell, int boardBitmapId);
    ~GraphicDialog() override;

    QSize boardSize() const { return m_boardSize; }
    // Top-left of the board on the stage: (320 - w/2, 240 - h/2).
    QPoint origin() const { return m_origin; }

    // A bitmap button with its top-left at `pos` (board coordinates). The image is
    // ctrl.res bitmap `bitmapId` (default: the button id). Returns its index.
    int addButton(int id, const QPoint &pos, int bitmapId = -1);
    QSize buttonSize(int index) const;
    // Fixed text (board coordinates).
    int addText(const QRect &rect, const QString &text, const QFont &font, const QColor &color,
                int flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
    void setText(int textIndex, const QString &text);
    // A picture drawn on the board (board coordinates).
    void addImage(const QImage &argb, const QPoint &pos);

    // --- Wizard windows (spec 05 §5.3): a board that changes with the page, radios,
    // edit fields, and page-scoped elements.
    void setBoard(int bitmapId);
    void setOrigin(const QPoint &origin);
    // Elements created after beginPage() are removed by clearPage().
    void beginPage();
    void clearPage();
    // A five-frame radio button (unchecked, focused, checked, disabled, focused-checked)
    // whose hot area covers the radio and its label art.
    int addRadio(int id, const QPoint &pos);
    // A five-frame tab button (normal, hover, pressed, disabled, selected); setChecked marks the
    // selected tab (spec 05 §5.3).
    int addTab(int id, const QPoint &pos);
    void setChecked(int id, bool checked);
    bool isChecked(int id) const;
    EditBox *addEdit(int id, const QRect &rect);
    EditBox *edit(int id) const;
    void setButtonVisible(int id, bool visible);
    void setButtonPosition(int id, const QPoint &pos);
    // Called with the id of the button the pointer is over, or 0 when over none.
    void setOnHover(std::function<void(int)> f) { m_onHover = std::move(f); }
    // Offered every key first; return true when handled.
    void setOnKey(std::function<bool(QKeyEvent *)> f) { m_onKey = std::move(f); }
    void setFocusEdit(int id);

    void setButtonEnabled(int id, bool enabled);
    void setFocusButton(int id);
    void loseFocus() override; // focus and hover frames go while a box is open over this dialog
    void clearFocus(); // no button has the keyboard focus (all frame 0 until one is hovered or clicked)
    int focusedButton() const;
    void setCancelResult(int id) { m_cancelResult = id; }
    // Called with the id of the pressed button (after the dialog closed itself, when
    // `closeOnButton` is true).
    void setOnButton(std::function<void(int)> f) { m_onButton = std::move(f); }
    void setCloseOnButton(bool close) { m_closeOnButton = close; }
    // Stage rectangle of a button, for tests.
    QRect buttonRect(int id) const;
    int frameOf(int id) const;

    // Optional hooks, offered the pointer events and the removal first (a hook that returns
    // true has handled the event); features use them for custom widgets on the board.
    std::function<bool(const QPoint &, Qt::MouseButton)> pressHook;
    std::function<bool(const QPoint &)> releaseHook;
    std::function<bool(const QPoint &)> moveHook;
    std::function<void()> removeHook;

    void open();   // hands the dialog to the shell
    void close(int result);

    void mouseMove(const QPoint &p) override;
    void mousePress(const QPoint &p, Qt::MouseButton b) override;
    void mouseRelease(const QPoint &p, Qt::MouseButton b) override;
    void keyPress(QKeyEvent *e) override;
    void remove() override;

private:
    int m_zBase = 1000;
    struct Button {
        int id = 0;
        SpritePtr sprite;
        int frameHeight = 0;
        bool enabled = true;
        bool hover = false;
        bool pressed = false;
        bool radio = false;
        bool tab = false;
        bool checked = false;
        bool visible = true;
        QSize hotSize;         // radios: hot area (radio plus label art)
    };
    int buttonAt(const QPoint &p) const;
    void refresh(int index);
    int nextEnabled(int from, int step) const;

    QSize m_boardSize;
    QPoint m_origin;
    SpritePtr m_board;
    std::vector<Button> m_buttons;
    struct TextInfo {
        QSize size;
        QFont font;
        QColor color;
        int flags;
    };
    std::vector<SpritePtr> m_texts;
    std::vector<TextInfo> m_textInfo; // what setText needs to draw a text again
    std::vector<SpritePtr> m_images;
    std::vector<std::unique_ptr<EditBox>> m_edits;
    size_t m_pageButtons = 0, m_pageTexts = 0, m_pageImages = 0, m_pageEdits = 0;
    int m_lastHover = 0;
    std::function<void(int)> m_onHover;
    std::function<bool(QKeyEvent *)> m_onKey;
    int m_focus = -1;
    int m_cancelResult = 2;
    bool m_closeOnButton = true;
    bool m_closed = false;
    std::function<void(int)> m_onButton;
};

// The shell's own dialogs (spec 03 §9).
namespace dialogs {

// An up/down (spin) control drawn as two bevelled buttons with arrows.
QImage spinImage(const QSize &size);
// A help dialog with the screen's help board and an OK button.
void showHelp(Shell &shell, const QString &text, int boardBitmap, std::function<void()> onClosed = {});
// A "Mavis says" message box (spec 03 §9.4). `buttons` are ctrl.res ids in button
// order. `result` receives the id of the pressed button (Cancel/other closes: 2).
void showMavisSays(Shell &shell, const QString &text, const std::vector<int> &buttons, std::function<void(int)> result,
                   int boardBitmap = 0, int focusButton = 0);
// A plain system-style dialog (grey, caption bar, centred text, OK and optionally Cancel push buttons)
// as the original's standard message boxes and the video-viewer disclaimer (spec 03 §9.6).
// `result` receives 1 (OK) or 2 (Cancel).
void showSystemMessage(Shell &shell, const QString &caption, const QString &text, bool withCancel, std::function<void(int)> result,
                       const QSize &size = QSize(481, 219));
// The About box (board 3023).
void showAbout(Shell &shell, std::function<void()> onClosed = {});

} // namespace dialogs

} // namespace qe
