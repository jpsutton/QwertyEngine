// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Sprite.h"

#include <QFont>
#include <QKeyEvent>
#include <QPoint>
#include <QRect>
#include <QString>

#include <functional>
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

    void setButtonEnabled(int id, bool enabled);
    void setFocusButton(int id);
    int focusedButton() const;
    void setCancelResult(int id) { m_cancelResult = id; }
    // Called with the id of the pressed button (after the dialog closed itself, when
    // `closeOnButton` is true).
    void setOnButton(std::function<void(int)> f) { m_onButton = std::move(f); }
    void setCloseOnButton(bool close) { m_closeOnButton = close; }
    // Stage rectangle of a button, for tests.
    QRect buttonRect(int id) const;
    int frameOf(int id) const;

    void open();   // hands the dialog to the shell
    void close(int result);

    void mouseMove(const QPoint &p) override;
    void mousePress(const QPoint &p, Qt::MouseButton b) override;
    void mouseRelease(const QPoint &p, Qt::MouseButton b) override;
    void keyPress(QKeyEvent *e) override;
    void remove() override;

private:
    struct Button {
        int id = 0;
        SpritePtr sprite;
        int frameHeight = 0;
        bool enabled = true;
        bool hover = false;
        bool pressed = false;
    };
    int buttonAt(const QPoint &p) const;
    void refresh(int index);
    int nextEnabled(int from, int step) const;

    QSize m_boardSize;
    QPoint m_origin;
    SpritePtr m_board;
    std::vector<Button> m_buttons;
    std::vector<SpritePtr> m_texts;
    std::vector<SpritePtr> m_images;
    int m_focus = -1;
    int m_cancelResult = 2;
    bool m_closeOnButton = true;
    bool m_closed = false;
    std::function<void(int)> m_onButton;
};

// The shell's own dialogs (spec 03 §9).
namespace dialogs {

// A help dialog with the screen's help board and an OK button.
void showHelp(Shell &shell, const QString &text, int boardBitmap, std::function<void()> onClosed = {});
// A "Mavis says" message box (spec 03 §9.4). `buttons` are ctrl.res ids in button
// order. `result` receives the id of the pressed button (Cancel/other closes: 2).
void showMavisSays(Shell &shell, const QString &text, const std::vector<int> &buttons, std::function<void(int)> result,
                   int boardBitmap = 0);
// The About box (board 3023).
void showAbout(Shell &shell, std::function<void()> onClosed = {});

} // namespace dialogs

} // namespace qe
