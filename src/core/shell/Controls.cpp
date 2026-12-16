// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Controls.h"

#include "shell/Text.h"

#include <QPainter>

#include <algorithm>

namespace qe {

namespace {

// One frame (`index`) of a vertical four-frame strip as an ARGB image.
QImage stripFrame(const SpritePtr &s, int index, int frames = 4)
{
    if (!s)
        return QImage();
    const int h = s->image.height() / frames;
    return s->image.copy(0, index * h, s->image.width(), h);
}

} // namespace

// ------------------------------------------------------------------- ListBox

ListBox::ListBox(Assets &assets, Stage &stage, int controlId, const QRect &rect, bool sorted, int scrollBase, int z)
    : m_assets(assets), m_stage(stage), m_id(controlId), m_rect(rect), m_sorted(sorted), m_scrollBase(scrollBase)
{
    m_up = assets.ctrl(scrollBase);
    m_down = assets.ctrl(scrollBase + 1);
    m_thumb = assets.ctrl(scrollBase + 3);
    m_track = assets.anyBitmap(controlId);
    if (!m_up.isNull())
        m_arrowH = m_up.image.height() / 4;
    if (!m_track.isNull())
        m_trackH = m_track.image.height() / 4;
    if (!m_thumb.isNull())
        m_thumbH = m_thumb.image.height() / 4;
    if (!m_up.isNull())
        m_barW = m_up.image.width();
    // The list's height is forced to 2 * arrow + track (spec 03 §8.6).
    m_rect.setHeight(2 * m_arrowH + m_trackH);
    m_sprite = std::make_shared<Sprite>();
    m_sprite->image = QImage(m_rect.size(), QImage::Format_ARGB32_Premultiplied);
    m_sprite->source = m_sprite->image.rect();
    m_sprite->pos = m_rect.topLeft();
    m_sprite->z = z;
    m_stage.add(m_sprite);
    redraw();
}

ListBox::~ListBox()
{
    m_stage.remove(m_sprite);
}

int ListBox::visibleRows() const
{
    return clientHeight() / rowHeight();
}

void ListBox::setItems(const QStringList &items)
{
    m_items = items;
    if (m_sorted)
        std::sort(m_items.begin(), m_items.end(), [](const QString &a, const QString &b) {
            return a.compare(b, Qt::CaseInsensitive) < 0;
        });
    m_current = -1;
    m_first = 0;
    redraw();
}

void ListBox::addItem(const QString &text)
{
    m_items.append(text);
    if (m_sorted)
        std::sort(m_items.begin(), m_items.end(), [](const QString &a, const QString &b) {
            return a.compare(b, Qt::CaseInsensitive) < 0;
        });
    redraw();
}

void ListBox::clear()
{
    m_items.clear();
    m_current = -1;
    m_first = 0;
    redraw();
}

int ListBox::rowOf(const QString &text) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i].compare(text, Qt::CaseInsensitive) == 0)
            return i;
    }
    return -1;
}

void ListBox::setCurrentRow(int row, bool notify)
{
    row = qBound(-1, row, int(m_items.size()) - 1);
    if (row == m_current)
        return;
    m_current = row;
    ensureCurrentVisible();
    redraw();
    if (notify && onSelectionChanged)
        onSelectionChanged();
}

void ListBox::ensureCurrentVisible()
{
    if (m_current < 0)
        return;
    if (m_current < m_first)
        m_first = m_current;
    else if (m_current >= m_first + visibleRows())
        m_first = m_current - visibleRows() + 1;
}

void ListBox::setVisible(bool v)
{
    m_sprite->visible = v;
    m_stage.touch();
}

QRect ListBox::thumbRect() const
{
    // Thumb travels inside the track between the arrows.
    const int trackTop = m_arrowH;
    const int travel = qMax(0, m_trackH - m_thumbH);
    const int maxFirst = qMax(1, int(m_items.size()) - visibleRows());
    const int y = trackTop + (m_items.size() > visibleRows() ? travel * m_first / maxFirst : 0);
    return QRect(barX(), y, m_barW, m_thumbH);
}

void ListBox::redraw()
{
    QImage &img = m_sprite->image;
    const int textW = barX();
    // Only the text area is painted white: the bar's transparent corners show the panel behind it.
    img.fill(Qt::transparent);
    QPainter p(&img);
    // The white area is a whole number of rows tall (round-6 PR8): the rest shows the panel behind.
    p.fillRect(QRect(0, 0, textW, clientHeight()), m_background);
    p.setClipRect(QRect(0, 0, textW, clientHeight()));
    QFont listFont = Fonts::font(Fonts::Dialog);
    listFont.setStyleStrategy(QFont::NoAntialias); // the original draws list text without smoothing
    p.setFont(listFont);
    const int rows = (clientHeight() + rowHeight() - 1) / rowHeight(); // the last row may be cut off
    for (int r = 0; r < rows; ++r) {
        const int index = m_first + r;
        if (index >= m_items.size())
            break;
        const QRect row(0, r * rowHeight(), textW, rowHeight());
        if (index == m_current) {
            p.fillRect(row, QColor(0, 0, 128)); // the Win98 default highlight
            p.setPen(Qt::white);
        } else {
            p.setPen(m_text);
        }
        p.drawText(row.adjusted(0, 0, -2, 0), Qt::AlignLeft | Qt::AlignVCenter, m_items[index]);
        if (index == m_current) {
            p.setPen(QPen(Qt::white, 1, Qt::DotLine));
            p.drawRect(row.adjusted(0, 0, -1, -1));
        }
    }
    p.setClipping(false);
    // Scroll bar: up arrow, track, down arrow, thumb (frame 0 each).
    const QPoint barTop(textW, 0);
    auto frame = [&](const Bitmap &b, int index) -> QImage {
        if (b.isNull())
            return QImage();
        const SpritePtr s = makeBitmapSprite(b, m_stage.palette(), true, 0);
        return stripFrame(s, index);
    };
    // All parts show frame 1 while the list has the focus (spec 03 §8.6).
    const int idle = m_focused ? 1 : 0;
    p.drawImage(barTop, frame(m_up, idle));
    p.drawImage(barTop + QPoint(0, m_arrowH), frame(m_track, idle));
    p.drawImage(barTop + QPoint(0, m_arrowH + m_trackH), frame(m_down, idle));
    p.drawImage(thumbRect().topLeft(), frame(m_thumb, m_dragThumb ? 2 : idle));
    // The bar sits 3 px left of the right edge; those last columns are not painted.
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.fillRect(QRect(m_rect.width() - 3, 0, 3, m_rect.height()), Qt::transparent);
    p.end();
    m_stage.touch();
}

int ListBox::rowAt(const QPoint &p) const
{
    const QPoint local = p - m_rect.topLeft();
    if (local.x() < 0 || local.x() >= barX() || local.y() < 0 || local.y() >= m_rect.height())
        return -1;
    const int row = m_first + local.y() / rowHeight();
    return row < m_items.size() ? row : -1;
}

void ListBox::scrollTo(int first)
{
    first = qBound(0, first, qMax(0, int(m_items.size()) - visibleRows()));
    if (first == m_first)
        return;
    m_first = first;
    redraw();
}

bool ListBox::mousePress(const QPoint &p, Qt::MouseButton b, qint64 nowMs)
{
    if (!m_sprite->visible || !m_rect.contains(p) || b != Qt::LeftButton || !m_enabled)
        return false;
    const QPoint local = p - m_rect.topLeft();
    if (local.x() >= barX()) {
        if (local.y() < m_arrowH) {
            scrollTo(m_first - 1);
        } else if (local.y() >= m_arrowH + m_trackH) {
            scrollTo(m_first + 1);
        } else if (thumbRect().contains(local)) {
            m_dragThumb = true;
            m_dragOffset = local.y() - thumbRect().top();
            redraw();
        } else {
            scrollTo(m_first + (local.y() < thumbRect().top() ? -visibleRows() : visibleRows()));
        }
        return true;
    }
    const int row = rowAt(p);
    if (row >= 0) {
        const bool double_ = row == m_lastClickRow && nowMs - m_lastClick <= 500;
        m_lastClick = nowMs;
        m_lastClickRow = row;
        m_current = row;
        redraw();
        // A click selects even the row that is already selected (Practice shows the item name then).
        if (onSelectionChanged)
            onSelectionChanged();
        if (double_ && onActivated)
            onActivated();
    }
    return true;
}

bool ListBox::mouseMove(const QPoint &p)
{
    if (!m_dragThumb)
        return false;
    const int travel = qMax(1, m_trackH - m_thumbH);
    const int y = p.y() - m_rect.top() - m_dragOffset - m_arrowH;
    const int maxFirst = qMax(0, int(m_items.size()) - visibleRows());
    scrollTo(qBound(0, y * maxFirst / travel, maxFirst));
    return true;
}

bool ListBox::mouseRelease(const QPoint &)
{
    if (!m_dragThumb)
        return false;
    m_dragThumb = false;
    redraw();
    return true;
}

bool ListBox::wheel(int delta)
{
    scrollTo(m_first - (delta > 0 ? 3 : -3));
    return true;
}

bool ListBox::keyPress(QKeyEvent *e)
{
    if (!m_sprite->visible || !m_enabled || m_items.isEmpty())
        return false;
    int row = m_current;
    switch (e->key()) {
    case Qt::Key_Up: row = qMax(0, m_current < 0 ? 0 : m_current - 1); break;
    case Qt::Key_Down: row = qMin(int(m_items.size()) - 1, m_current + 1); break;
    case Qt::Key_PageUp: row = qMax(0, m_current - visibleRows()); break;
    case Qt::Key_PageDown: row = qMin(int(m_items.size()) - 1, m_current + visibleRows()); break;
    case Qt::Key_Home: row = 0; break;
    case Qt::Key_End: row = int(m_items.size()) - 1; break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_current >= 0 && onActivated)
            onActivated();
        return true;
    default: return false;
    }
    setCurrentRow(row, true);
    return true;
}

// ------------------------------------------------------------------- TextBox

TextBox::TextBox(Stage &stage, int controlId, const QRect &rect, int z)
    : m_stage(stage), m_id(controlId), m_rect(rect), m_font(Fonts::font(Fonts::Dialog))
{
    m_sprite = std::make_shared<Sprite>();
    m_sprite->pos = rect.topLeft();
    m_sprite->z = z;
    m_sprite->passThrough = true;
    m_stage.add(m_sprite);
    redraw();
}

TextBox::~TextBox()
{
    m_stage.remove(m_sprite);
}

void TextBox::setText(const QString &text)
{
    m_textValue = text;
    redraw();
}

void TextBox::setVisible(bool v)
{
    m_sprite->visible = v;
    m_stage.touch();
}

void TextBox::redraw()
{
    m_sprite->image = renderText(m_textValue, m_rect.size(), m_font, m_color, m_flags);
    m_sprite->source = m_sprite->image.rect();
    m_stage.touch();
}

// ------------------------------------------------------------------- EditBox

EditBox::EditBox(Stage &stage, int controlId, const QRect &rect, int z)
    : m_stage(stage), m_id(controlId), m_rect(rect), m_font(Fonts::font(Fonts::Dialog))
{
    m_sprite = std::make_shared<Sprite>();
    m_sprite->pos = rect.topLeft();
    m_sprite->z = z;
    m_stage.add(m_sprite);
    redraw();
}

EditBox::~EditBox()
{
    m_stage.remove(m_sprite);
}

void EditBox::setText(const QString &t, bool caretAtStart)
{
    m_value = t.left(m_maxLength);
    m_caret = caretAtStart ? 0 : int(m_value.size());
    redraw();
}

void EditBox::setVisible(bool v)
{
    m_sprite->visible = v;
    m_stage.touch();
}

void EditBox::redraw()
{
    QImage img(m_rect.size(), QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::white); // an edit field is black on white
    QPainter p(&img);
    p.setFont(m_font);
    p.setPen(Qt::black);
    const QRect inner = QRect(QPoint(0, 0), m_rect.size()).adjusted(3, 0, -3, 0);
    p.drawText(inner, (m_centered ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignVCenter | Qt::TextSingleLine, m_value);
    if (m_focused && !m_readOnly) {
        const QFontMetrics fm(m_font);
        const int textW = fm.horizontalAdvance(m_value);
        const int startX = m_centered ? inner.left() + (inner.width() - textW) / 2 : inner.left();
        const int x = startX + fm.horizontalAdvance(m_value.left(m_caret));
        p.drawLine(x, 3, x, m_rect.height() - 4);
    }
    p.setPen(Qt::black);
    p.drawRect(QRect(QPoint(0, 0), m_rect.size()).adjusted(0, 0, -1, -1));
    p.end();
    m_sprite->image = img;
    m_sprite->source = img.rect();
    m_stage.touch();
}

bool EditBox::mousePress(const QPoint &p)
{
    if (!m_sprite->visible || !m_rect.contains(p))
        return false;
    m_focused = true;
    redraw();
    return true;
}

bool EditBox::keyPress(QKeyEvent *e)
{
    if (!m_focused || !m_sprite->visible)
        return false;
    bool changed = false;
    switch (e->key()) {
    case Qt::Key_Left: m_caret = qMax(0, m_caret - 1); break;
    case Qt::Key_Right: m_caret = qMin(int(m_value.size()), m_caret + 1); break;
    case Qt::Key_Home: m_caret = 0; break;
    case Qt::Key_End: m_caret = int(m_value.size()); break;
    case Qt::Key_Backspace:
        if (!m_readOnly && m_caret > 0) {
            m_value.remove(m_caret - 1, 1);
            --m_caret;
            changed = true;
        }
        break;
    case Qt::Key_Delete:
        if (!m_readOnly && m_caret < m_value.size()) {
            m_value.remove(m_caret, 1);
            changed = true;
        }
        break;
    default: {
        const QString t = e->text();
        if (t.isEmpty() || !t[0].isPrint() || (e->modifiers() & (Qt::ControlModifier | Qt::AltModifier)))
            return false;
        if (m_readOnly)
            return true;
        for (QChar c : t) {
            if (m_value.size() >= m_maxLength)
                break;
            if (m_validator && !m_validator(c))
                continue;
            m_value.insert(m_caret++, c);
            changed = true;
        }
        break;
    }
    }
    redraw();
    if (changed && onChanged)
        onChanged();
    return true;
}

} // namespace qe
