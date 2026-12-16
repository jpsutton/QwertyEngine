// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Stage.h"
#include "shell/Assets.h"

#include <QFont>
#include <QKeyEvent>
#include <QString>
#include <QStringList>

#include <functional>

namespace qe {

// The owner-drawn controls of a CONTROLS section and of the dialogs (spec 03 §8.6):
// a list box with the original's bitmap scroll bar, a static text area and an edit
// field. Each draws itself into one sprite on the stage.
class ListBox
{
    int m_clientH = -1;
public:
    // `rect` is the control's position and width; its height is forced to
    // 2 * arrow-frame height + track-frame height (spec 03 §8.6). `scrollBase` is the
    // ctrl.res id of the up arrow (down = +1, thumb = +3): 20, or 12145 for the VCR.
    ListBox(Assets &assets, Stage &stage, int controlId, const QRect &rect, bool sorted, int scrollBase, int z);
    ~ListBox();

    void setItems(const QStringList &items);
    void addItem(const QString &text);
    void clear();
    int count() const { return m_items.size(); }
    QString itemText(int row) const { return row >= 0 && row < m_items.size() ? m_items[row] : QString(); }
    int currentRow() const { return m_current; }
    void setCurrentRow(int row, bool notify = false);
    int rowOf(const QString &text) const;

    void setColors(const QColor &text, const QColor &background) { m_text = text; m_background = background; redraw(); }
    void setVisible(bool v);
    bool visible() const { return m_sprite->visible; }
    void setEnabled(bool e) { m_enabled = e; }
    void setFocused(bool f)
    {
        if (f != m_focused) {
            m_focused = f;
            redraw();
        }
    }
    QRect rect() const { return m_rect; }
    int controlId() const { return m_id; }
    SpritePtr sprite() const { return m_sprite; }
    int rowHeight() const { return 14; }
    int visibleRows() const;
    // Height of the white item area; by default the control height minus the 6 px non-client strip.
    void setClientHeight(int h) { m_clientH = h; redraw(); }
    int clientHeight() const { return m_clientH > 0 ? m_clientH : m_rect.height() - 6; }

    bool mousePress(const QPoint &p, Qt::MouseButton b, qint64 nowMs);
    bool mouseMove(const QPoint &p);
    bool mouseRelease(const QPoint &p);
    bool wheel(int delta);
    bool keyPress(QKeyEvent *e);

    std::function<void()> onSelectionChanged;
    std::function<void()> onActivated; // double click or Enter

private:
    void redraw();
    int rowAt(const QPoint &p) const;
    void scrollTo(int first);
    void ensureCurrentVisible();
    QRect thumbRect() const;

    Assets &m_assets;
    Stage &m_stage;
    int m_id;
    QRect m_rect;
    bool m_sorted;
    int m_scrollBase;
    QStringList m_items;
    int m_current = -1;
    int m_first = 0;
    bool m_enabled = true;
    QColor m_text{Qt::black};
    QColor m_background{Qt::white};
    SpritePtr m_sprite;
    Bitmap m_up, m_down, m_thumb, m_track;
    int m_arrowH = 19;
    int m_trackH = 64;
    int m_thumbH = 13;
    int m_barW = 24;
    bool m_focused = false;
    // The scroll bar's left edge: 27 px from the right (the last 3 columns stay unpainted).
    int barX() const { return m_rect.width() - 27; }
    bool m_dragThumb = false;
    int m_dragOffset = 0;
    qint64 m_lastClick = -1000;
    int m_lastClickRow = -1;
};

class TextBox
{
public:
    TextBox(Stage &stage, int controlId, const QRect &rect, int z);
    ~TextBox();

    void setText(const QString &text);
    QString text() const { return m_textValue; }
    void setFont(const QFont &f) { m_font = f; redraw(); }
    void setColor(const QColor &c) { m_color = c; redraw(); }
    void setAlignment(int flags) { m_flags = flags; redraw(); }
    void setVisible(bool v);
    int controlId() const { return m_id; }
    QRect rect() const { return m_rect; }
    SpritePtr sprite() const { return m_sprite; }

private:
    void redraw();

    Stage &m_stage;
    int m_id;
    QRect m_rect;
    QString m_textValue;
    QFont m_font;
    QColor m_color{Qt::black};
    int m_flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap;
    SpritePtr m_sprite;
};

class EditBox
{
public:
    EditBox(Stage &stage, int controlId, const QRect &rect, int z);
    ~EditBox();

    QString text() const { return m_value; }
    void setText(const QString &t, bool caretAtStart = false);
    void setReadOnly(bool r) { m_readOnly = r; }
    void setMaxLength(int n) { m_maxLength = n; }
    void setFont(const QFont &f) { m_font = f; redraw(); }
    void setCentered(bool c) { m_centered = c; redraw(); }
    void setFocused(bool f) { m_focused = f; redraw(); }
    void setVisible(bool v);
    // Only characters for which this returns true are accepted.
    void setValidator(std::function<bool(QChar)> v) { m_validator = std::move(v); }
    int controlId() const { return m_id; }
    QRect rect() const { return m_rect; }
    bool focused() const { return m_focused; }

    bool keyPress(QKeyEvent *e);
    bool mousePress(const QPoint &p);

    std::function<void()> onChanged;

private:
    void redraw();

    Stage &m_stage;
    int m_id;
    QRect m_rect;
    QString m_value;
    int m_caret = 0;
    bool m_readOnly = false;
    bool m_focused = false;
    bool m_centered = false;
    int m_maxLength = 255;
    QFont m_font;
    std::function<bool(QChar)> m_validator;
    SpritePtr m_sprite;
};

} // namespace qe
