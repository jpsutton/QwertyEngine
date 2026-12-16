// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Dialog.h"

#include "shell/Shell.h"
#include "shell/Text.h"

#include <QPainter>
#include <QPolygon>

namespace qe {

namespace {
}

// -------------------------------------------------------------- GraphicDialog

GraphicDialog::GraphicDialog(Shell &shell, int boardBitmapId) : Dialog(shell)
{
    m_zBase = 1000 + 20 * shell.dialogDepth(); // a dialog opened over another one paints above it
    const Bitmap board = shell.assets().mavis(boardBitmapId);
    if (!board.isNull()) {
        // Boards are drawn in the bitmap's own colours, never remapped to the screen palette (spec 07 §4.3).
        m_board = makeBitmapSprite(board, paletteOf(board.image), false);
        m_board->fixedColours = true;
        m_boardSize = board.image.size();
    } else {
        m_board = std::make_shared<Sprite>();
        m_boardSize = QSize(415, 265);
        m_board->image = QImage(m_boardSize, QImage::Format_ARGB32_Premultiplied);
        m_board->image.fill(QColor(192, 192, 192));
        m_board->source = m_board->image.rect();
        m_board->opaque = true;
    }
    // Centred on the 640x480 client area: (320 - floor(w/2), 240 - floor(h/2)).
    m_origin = QPoint(320 - m_boardSize.width() / 2, 240 - m_boardSize.height() / 2);
    m_board->pos = m_origin;
    m_board->z = m_zBase;
    shell.stage().add(m_board);
}

GraphicDialog::~GraphicDialog()
{
    remove();
}

void GraphicDialog::remove()
{
    if (removeHook)
        removeHook();
    m_edits.clear();
    Stage &st = shell().stage();
    if (m_board)
        st.remove(m_board);
    for (const Button &b : m_buttons)
        st.remove(b.sprite);
    for (const SpritePtr &s : m_texts)
        st.remove(s);
    for (const SpritePtr &s : m_images)
        st.remove(s);
    m_buttons.clear();
    m_texts.clear();
    m_textInfo.clear();
    m_images.clear();
    m_board.reset();
}

int GraphicDialog::addButton(int id, const QPoint &pos, int bitmapId)
{
    Button b;
    b.id = id;
    const Bitmap bm = shell().assets().anyBitmap(bitmapId >= 0 ? bitmapId : id);
    if (!bm.isNull()) {
        b.sprite = makeBitmapSprite(bm, shell().stage().palette(), true, 0);
        b.frameHeight = bm.image.height() / 4;
        b.sprite->source = QRect(0, 0, bm.image.width(), b.frameHeight);
    } else {
        b.sprite = std::make_shared<Sprite>();
        b.sprite->image = QImage(QSize(70, 22), QImage::Format_ARGB32_Premultiplied);
        b.sprite->image.fill(QColor(160, 160, 160));
        b.sprite->source = b.sprite->image.rect();
        b.frameHeight = 22;
    }
    b.sprite->pos = m_origin + pos;
    b.sprite->z = (m_zBase + 1);
    shell().stage().add(b.sprite);
    m_buttons.push_back(std::move(b));
    bool editFocused = false;
    for (const auto &e : m_edits)
        editFocused |= e->focused();
    if (m_focus < 0 && !editFocused)
        m_focus = int(m_buttons.size()) - 1;
    refresh(int(m_buttons.size()) - 1);
    return int(m_buttons.size()) - 1;
}

QSize GraphicDialog::buttonSize(int index) const
{
    if (index < 0 || index >= int(m_buttons.size()))
        return QSize();
    return m_buttons[size_t(index)].sprite->source.size();
}

int GraphicDialog::addText(const QRect &rect, const QString &text, const QFont &font, const QColor &color, int flags)
{
    SpritePtr s = makeTextSprite(text, rect.translated(m_origin), font, color, (m_zBase + 1), flags);
    s->passThrough = true;
    shell().stage().add(s);
    m_texts.push_back(s);
    m_textInfo.push_back({rect.size(), font, color, flags});
    return int(m_texts.size()) - 1;
}

void GraphicDialog::setText(int textIndex, const QString &text)
{
    if (textIndex < 0 || textIndex >= int(m_texts.size()))
        return;
    const TextInfo &t = m_textInfo[size_t(textIndex)];
    const SpritePtr fresh = spriteFromImage(renderText(text, t.size, t.font, t.color, t.flags), QPoint(), 0);
    SpritePtr &s = m_texts[size_t(textIndex)];
    s->image = fresh->image;
    s->source = fresh->source;
    shell().stage().touch();
}

void GraphicDialog::addImage(const QImage &argb, const QPoint &pos)
{
    SpritePtr s = spriteFromImage(argb, m_origin + pos, (m_zBase + 1));
    s->passThrough = true;
    shell().stage().add(s);
    m_images.push_back(s);
}

void GraphicDialog::setBoard(int bitmapId)
{
    const Bitmap board = shell().assets().mavis(bitmapId);
    if (board.isNull())
        return;
    Stage &st = shell().stage();
    st.remove(m_board);
    m_board = makeBitmapSprite(board, paletteOf(board.image), false);
    m_board->fixedColours = true;
    m_boardSize = board.image.size();
    m_board->pos = m_origin;
    m_board->z = m_zBase;
    st.add(m_board);
}

void GraphicDialog::setOrigin(const QPoint &origin)
{
    const QPoint delta = origin - m_origin;
    m_origin = origin;
    if (m_board)
        m_board->pos = origin;
    for (Button &b : m_buttons)
        b.sprite->pos += delta;
    for (const SpritePtr &s : m_texts)
        s->pos += delta;
    for (const SpritePtr &s : m_images)
        s->pos += delta;
    shell().stage().touch();
}

void GraphicDialog::beginPage()
{
    m_pageButtons = m_buttons.size();
    m_pageTexts = m_texts.size();
    m_pageImages = m_images.size();
    m_pageEdits = m_edits.size();
}

void GraphicDialog::clearPage()
{
    Stage &st = shell().stage();
    while (m_buttons.size() > m_pageButtons) {
        st.remove(m_buttons.back().sprite);
        m_buttons.pop_back();
    }
    while (m_texts.size() > m_pageTexts) {
        st.remove(m_texts.back());
        m_texts.pop_back();
        m_textInfo.pop_back();
    }
    while (m_images.size() > m_pageImages) {
        st.remove(m_images.back());
        m_images.pop_back();
    }
    while (m_edits.size() > m_pageEdits)
        m_edits.pop_back();
    if (m_focus >= int(m_buttons.size()))
        m_focus = m_buttons.empty() ? -1 : 0;
    st.touch();
}

int GraphicDialog::addTab(int id, const QPoint &pos)
{
    const int index = addButton(id, pos);
    Button &b = m_buttons[size_t(index)];
    b.tab = true;
    if (m_focus == index)
        m_focus = -1; // tabs carry no tab stop: the focus starts on a page control (spec 05 §5.4)
    if (const Bitmap bm = shell().assets().anyBitmap(id); !bm.isNull()) {
        b.frameHeight = bm.image.height() / 5;
        b.sprite->source = QRect(0, 0, bm.image.width(), b.frameHeight);
    }
    refresh(index);
    return index;
}

int GraphicDialog::addRadio(int id, const QPoint &pos)
{
    Button b;
    b.id = id;
    b.radio = true;
    const Bitmap bm = shell().assets().anyBitmap(id);
    if (!bm.isNull()) {
        b.sprite = makeBitmapSprite(bm, shell().stage().palette(), true, 0);
        b.frameHeight = bm.image.height() / 5;
        b.sprite->source = QRect(0, 0, bm.image.width(), b.frameHeight);
    } else {
        b.sprite = std::make_shared<Sprite>();
        b.sprite->image = QImage(QSize(15, 10), QImage::Format_ARGB32_Premultiplied);
        b.sprite->image.fill(Qt::black);
        b.sprite->source = b.sprite->image.rect();
        b.frameHeight = 10;
    }
    b.hotSize = QSize(qMax(70, b.sprite->source.width()), qMax(17, b.sprite->source.height()));
    b.sprite->pos = m_origin + pos;
    b.sprite->z = (m_zBase + 1);
    shell().stage().add(b.sprite);
    m_buttons.push_back(std::move(b));
    refresh(int(m_buttons.size()) - 1);
    return int(m_buttons.size()) - 1;
}

void GraphicDialog::setChecked(int id, bool checked)
{
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].id == id && (m_buttons[i].radio || m_buttons[i].tab)) {
            m_buttons[i].checked = checked;
            refresh(int(i));
        }
    }
}

bool GraphicDialog::isChecked(int id) const
{
    for (const Button &b : m_buttons) {
        if (b.id == id && b.radio)
            return b.checked;
    }
    return false;
}

EditBox *GraphicDialog::addEdit(int id, const QRect &rect)
{
    m_edits.push_back(std::make_unique<EditBox>(shell().stage(), id, rect.translated(m_origin), (m_zBase + 1)));
    return m_edits.back().get();
}

EditBox *GraphicDialog::edit(int id) const
{
    for (const auto &e : m_edits) {
        if (e->controlId() == id)
            return e.get();
    }
    return nullptr;
}

void GraphicDialog::setFocusEdit(int id)
{
    for (const auto &e : m_edits)
        e->setFocused(e->controlId() == id);
    // With an edit focused no button has the keyboard focus (their frame stays 0).
    if (m_focus >= 0 && id != 0) {
        const int old = m_focus;
        m_focus = -1;
        if (old < int(m_buttons.size()))
            refresh(old);
    }
}

void GraphicDialog::setButtonVisible(int id, bool visible)
{
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].id == id) {
            m_buttons[i].visible = visible;
            m_buttons[i].sprite->visible = visible;
        }
    }
    shell().stage().touch();
}

void GraphicDialog::setButtonPosition(int id, const QPoint &pos)
{
    for (Button &b : m_buttons) {
        if (b.id == id)
            b.sprite->pos = m_origin + pos;
    }
    shell().stage().touch();
}

void GraphicDialog::setButtonEnabled(int id, bool enabled)
{
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].id == id) {
            m_buttons[i].enabled = enabled;
            refresh(int(i));
        }
    }
}

void GraphicDialog::loseFocus()
{
    clearFocus();
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].hover) {
            m_buttons[i].hover = false;
            m_buttons[i].pressed = false;
            refresh(int(i));
        }
    }
    m_lastHover = 0;
}

void GraphicDialog::clearFocus()
{
    const int old = m_focus;
    m_focus = -1;
    if (old >= 0 && old < int(m_buttons.size()))
        refresh(old);
}

void GraphicDialog::setFocusButton(int id)
{
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].id == id) {
            const int old = m_focus;
            m_focus = int(i);
            if (old >= 0)
                refresh(old);
            refresh(m_focus);
        }
    }
}

int GraphicDialog::focusedButton() const
{
    return m_focus >= 0 && m_focus < int(m_buttons.size()) ? m_buttons[size_t(m_focus)].id : -1;
}

QRect GraphicDialog::buttonRect(int id) const
{
    for (const Button &b : m_buttons) {
        if (b.id == id)
            return QRect(b.sprite->pos, b.sprite->source.size());
    }
    return QRect();
}

int GraphicDialog::frameOf(int id) const
{
    for (const Button &b : m_buttons) {
        if (b.id == id)
            return b.frameHeight > 0 ? b.sprite->source.top() / b.frameHeight : 0;
    }
    return -1;
}

void GraphicDialog::refresh(int index)
{
    Button &b = m_buttons[size_t(index)];
    int frame = 0;
    if (b.radio) {
        const bool focused = b.hover || index == m_focus;
        frame = !b.enabled ? 3 : b.checked ? (focused ? 4 : 2) : (focused ? 1 : 0);
    } else if (b.tab) {
        // Tabs are radio buttons: disabled 3, selected + focused 4, selected 2, focused 1, else 0.
        const bool focused = b.hover || index == m_focus;
        frame = !b.enabled ? 3 : b.checked ? (focused ? 4 : 2) : (focused ? 1 : 0);
    } else if (!b.enabled) {
        frame = 3;
    } else if (b.pressed) {
        frame = 2;
    } else if (b.hover || index == m_focus) {
        frame = 1;
    }
    b.sprite->setFrame(frame, b.frameHeight);
    shell().stage().touch();
}

int GraphicDialog::buttonAt(const QPoint &p) const
{
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        const Button &b = m_buttons[i];
        if (!b.visible)
            continue;
        if (b.radio ? QRect(b.sprite->pos, b.hotSize).contains(p) : b.sprite->hits(p))
            return int(i);
    }
    return -1;
}

void GraphicDialog::open()
{
    shell().openDialog(std::unique_ptr<Dialog>(this));
}

void GraphicDialog::close(int result)
{
    if (m_closed)
        return;
    m_closed = true;
    auto callback = m_onButton;
    shell().closeDialog(this); // this object lives on until the shell's next idle pass
    if (callback)
        callback(result);
}

void GraphicDialog::mouseMove(const QPoint &p)
{
    if (moveHook && moveHook(p))
        return;
    const int over = buttonAt(p);
    const int overId = over >= 0 ? m_buttons[size_t(over)].id : 0;
    if (overId != m_lastHover) {
        m_lastHover = overId;
        if (m_onHover)
            m_onHover(overId);
    }
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        const bool hover = int(i) == over && m_buttons[i].enabled;
        if (m_buttons[i].hover != hover) {
            m_buttons[i].hover = hover;
            if (!hover)
                m_buttons[i].pressed = false;
            else if (!m_buttons[i].tab && int(i) != m_focus) {
                // A hovered push button takes the keyboard focus (spec 03 §8.5): one focused button at a time.
                const int old = m_focus;
                m_focus = int(i);
                if (old >= 0 && old < int(m_buttons.size()))
                    refresh(old);
            }
            refresh(int(i));
        }
    }
}

void GraphicDialog::mousePress(const QPoint &p, Qt::MouseButton b)
{
    if (pressHook && pressHook(p, b))
        return;
    if (b != Qt::LeftButton)
        return;
    for (const auto &ed : m_edits) {
        if (ed->mousePress(p)) {
            setFocusEdit(ed->controlId());
            return;
        }
    }
    const int i = buttonAt(p);
    if (i >= 0 && m_buttons[size_t(i)].enabled) {
        m_buttons[size_t(i)].pressed = true;
        const int old = m_focus;
        m_focus = i;
        if (old >= 0 && old != i)
            refresh(old);
        refresh(i);
    }
}

void GraphicDialog::mouseRelease(const QPoint &p, Qt::MouseButton b)
{
    if (releaseHook && releaseHook(p))
        return;
    if (b != Qt::LeftButton)
        return;
    const int i = buttonAt(p);
    for (size_t k = 0; k < m_buttons.size(); ++k) {
        if (m_buttons[k].pressed) {
            m_buttons[k].pressed = false;
            refresh(int(k));
        }
    }
    if (i >= 0 && m_buttons[size_t(i)].enabled) {
        shell().playEffect(3600);
        const int id = m_buttons[size_t(i)].id;
        if (m_closeOnButton)
            close(id);
        else if (m_onButton)
            m_onButton(id);
    }
}

int GraphicDialog::nextEnabled(int from, int step) const
{
    const int n = int(m_buttons.size());
    for (int k = 1; k <= n; ++k) {
        const int i = ((from + step * k) % n + n) % n;
        if (m_buttons[size_t(i)].enabled && !m_buttons[size_t(i)].tab)
            return i;
    }
    return from;
}

void GraphicDialog::keyPress(QKeyEvent *e)
{
    if (m_onKey && m_onKey(e))
        return;
    for (const auto &ed : m_edits) {
        if (ed->keyPress(e))
            return;
    }
    switch (e->key()) {
    case Qt::Key_Escape:
        close(m_cancelResult);
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_focus >= 0 && m_buttons[size_t(m_focus)].enabled) {
            const int id = m_buttons[size_t(m_focus)].id;
            shell().playEffect(3600);
            if (m_closeOnButton)
                close(id);
            else if (m_onButton)
                m_onButton(id);
        }
        break;
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        if (!m_buttons.empty()) {
            const int old = m_focus;
            m_focus = nextEnabled(m_focus < 0 ? 0 : m_focus, e->key() == Qt::Key_Backtab ? -1 : 1);
            if (old >= 0)
                refresh(old);
            refresh(m_focus);
        }
        break;
    default:
        break;
    }
}

// --------------------------------------------------------------------- dialogs

namespace dialogs {

namespace {

QRect centredIn(const QSize &s, const QRect &area)
{
    return QRect(area.left() + (area.width() - s.width()) / 2, area.top() + (area.height() - s.height()) / 2, s.width(),
                 s.height());
}

} // namespace

QImage spinImage(const QSize &size)
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(QColor(192, 192, 192));
    QPainter p(&img);
    const int half = size.height() / 2;
    for (int k = 0; k < 2; ++k) {
        const QRect b(0, k * half, size.width(), k == 0 ? half : size.height() - half);
        p.setPen(Qt::white);
        p.drawLine(b.topLeft(), b.topRight());
        p.drawLine(b.topLeft(), b.bottomLeft());
        p.setPen(QColor(128, 128, 128));
        p.drawLine(b.bottomLeft(), b.bottomRight());
        p.drawLine(b.topRight(), b.bottomRight());
        p.setPen(Qt::black);
        p.setBrush(Qt::black);
        const QPoint c(b.center().x() + 1, b.center().y() + 1);
        const QPolygon tri = k == 0 ? QPolygon({c + QPoint(-3, 1), c + QPoint(3, 1), c + QPoint(0, -2)})
                                    : QPolygon({c + QPoint(-3, -1), c + QPoint(3, -1), c + QPoint(0, 2)});
        p.drawPolygon(tri);
    }
    p.end();
    return img;
}

void showHelp(Shell &shell, const QString &text, int boardBitmap, std::function<void()> onClosed)
{
    const int board = boardBitmap > 0 ? boardBitmap : 13107;
    const bool generic = board == 13107;
    const QRect textRect = generic ? QRect(QPoint(67, 59), QPoint(340, 163)) : QRect(QPoint(67, 53), QPoint(349, 125));
    const QRect okArea = generic ? QRect(QPoint(8, 209), QPoint(407, 258)) : QRect(QPoint(9, 215), QPoint(247, 260));
    const Bitmap ok = shell.assets().anyBitmap(1);
    const QSize okSize = ok.isNull() ? QSize(66, 22) : QSize(ok.image.width(), ok.image.height() / 4);

    auto *dialog = new GraphicDialog(shell, board);
    dialog->addText(textRect, text, Fonts::font(Fonts::Dialog), Qt::black);
    dialog->addButton(1, centredIn(okSize, okArea).topLeft());
    dialog->setOnButton([onClosed](int) {
        if (onClosed)
            onClosed();
    });
    dialog->setCancelResult(1);
    dialog->open();
}

void showMavisSays(Shell &shell, const QString &text, const std::vector<int> &buttons, std::function<void(int)> result,
                   int boardBitmap, int focusButton)
{
    const int board = boardBitmap > 0 ? boardBitmap : 13100;
    const bool generic = board == 13100;
    const bool yesNo = buttons.size() == 2 && buttons[0] == 6 && buttons[1] == 7;
    // The Yes/No box (DIALOG 209) has its own rectangles (spec 03 §9.4).
    const QRect textRect = yesNo ? QRect(QPoint(72, 56), QPoint(339, 157)) : generic ? QRect(QPoint(67, 59), QPoint(340, 163)) : QRect(QPoint(65, 48), QPoint(348, 129));
    // The corners are exclusive: the original's rows are 33 px high etc.
    auto row = [](QPoint a, QPoint b) { return QRect(a, QSize(b.x() - a.x(), b.y() - a.y())); };
    const QRect rowA = generic ? row(QPoint(9, 209), QPoint(407, 258)) : row(QPoint(9, 215), QPoint(253, 260));
    const QRect rowB = generic ? row(QPoint(9, 170), QPoint(408, 205)) : row(QPoint(9, 166), QPoint(253, 211));
    const QRect rowC = generic ? row(QPoint(9, 170), QPoint(408, 205)) : row(QPoint(9, 133), QPoint(253, 166));

    auto *d = new GraphicDialog(shell, board);
    // Each line centred, the block centred vertically in the text rectangle.
    d->addText(textRect, text, Fonts::font(Fonts::Dialog), Qt::black, Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap);

    // Measure the buttons first.
    std::vector<QSize> sizes;
    for (int id : buttons) {
        const Bitmap bm = shell.assets().anyBitmap(id);
        sizes.push_back(bm.isNull() ? QSize(74, 22) : QSize(bm.image.width(), bm.image.height() / 4));
    }
    auto place = [&](size_t index, const QPoint &pos) { d->addButton(buttons[index], pos); };
    auto centreInRow = [&](size_t index, const QRect &row) { place(index, centredIn(sizes[index], row).topLeft()); };
    // `n` buttons side by side in a row with equal gaps (n + 1 gaps).
    auto spread = [&](std::vector<size_t> idx, const QRect &row) {
        int total = 0;
        for (size_t i : idx)
            total += sizes[i].width();
        const int gap = (row.width() - total) / int(idx.size() + 1);
        int x = row.left() + gap;
        for (size_t i : idx) {
            place(i, QPoint(x, row.top() + (row.height() - sizes[i].height()) / 2));
            x += sizes[i].width() + gap;
        }
    };

    if (yesNo) {
        // Yes centred on x 140, No on x 273 of a 400 px row (thirds), both at y 221.
        place(0, QPoint(140 - sizes[0].width() / 2, 221));
        place(1, QPoint(273 - sizes[1].width() / 2, 221));
    } else if (buttons.size() == 1) {
        centreInRow(0, rowA);
    } else if (buttons.size() == 2) {
        if (rowA.width() >= sizes[0].width() + sizes[1].width() + 10) {
            spread({0, 1}, rowA);
        } else {
            centreInRow(0, rowB);
            centreInRow(1, rowA);
        }
    } else if (buttons.size() >= 3) {
        if (rowA.width() >= sizes[0].width() + 2 * sizes[1].width() + 20) {
            spread({0, 1, 2}, rowA);
        } else if (rowB.width() >= sizes[1].width() + 10 + sizes[2].width()) {
            spread({0, 1}, rowB);
            centreInRow(2, rowA);
        } else {
            centreInRow(0, rowC);
            centreInRow(1, rowB);
            centreInRow(2, rowA);
        }
    }
    // Results: Enter Classroom (12513) and OK (1) give 1; Continue (1114), Cancel (2)
    // and any other way of closing give 2; every other button gives its own id.
    d->setCancelResult(2);
    // The defaults box starts with Enter Classroom focused.
    for (int id : buttons)
        if (id == 12513)
            d->setFocusButton(12513);
    d->setOnButton([result](int id) {
        if (!result)
            return;
        if (id == 12513 || id == 1)
            result(1);
        else if (id == 1114 || id == 2)
            result(2);
        else
            result(id);
    });
    if (focusButton)
        d->setFocusButton(focusButton);
    d->open();
}

namespace {

class SystemDialog : public Dialog
{
public:
    SystemDialog(Shell &shell, const QString &caption, const QString &text, bool withCancel, std::function<void(int)> result, const QSize &size)
        : Dialog(shell), m_result(std::move(result)), m_cancel(withCancel), m_size(size)
    {
        m_origin = QPoint((640 - size.width()) / 2, (480 - size.height()) / 2);
        m_caption = caption;
        m_text = text;
        const QSize bs(75, 23);
        m_template = size.width() >= 400; // the disclaimer's dialog template (round-6 VCR1)
        if (m_template) {
            // Buttons 50 x 14 dialog units at (50,92) and (145,92); 8 x 16 px per unit pair here.
            m_ok = QRect(QPoint(100, size.height() - 35), QSize(100, 28));
            m_cancelRect = QRect(QPoint(290, size.height() - 35), QSize(100, 28));
        } else if (withCancel) {
            m_ok = QRect(QPoint(size.width() / 2 - bs.width() - 6, size.height() - bs.height() - 12), bs);
            m_cancelRect = QRect(QPoint(size.width() / 2 + 6, size.height() - bs.height() - 12), bs);
        } else {
            m_ok = QRect(QPoint((size.width() - bs.width()) / 2, size.height() - bs.height() - 12), bs);
        }
        m_sprite = std::make_shared<Sprite>();
        m_sprite->pos = m_origin;
        m_sprite->z = 1000 + 20 * shell.dialogDepth(); // above every dialog already open
        m_sprite->opaque = true;
        shell.stage().add(m_sprite);
        draw();
    }

    void mouseMove(const QPoint &p) override
    {
        const int h = hit(p - m_origin);
        if (h != m_hover) {
            m_hover = h;
            draw();
        }
    }
    void mousePress(const QPoint &p, Qt::MouseButton b) override
    {
        if (b == Qt::LeftButton) {
            m_pressed = hit(p - m_origin);
            draw();
        }
    }
    void mouseRelease(const QPoint &p, Qt::MouseButton b) override
    {
        if (b != Qt::LeftButton)
            return;
        const int h = hit(p - m_origin);
        const int pressed = m_pressed;
        m_pressed = 0;
        if (h && h == pressed)
            finish(h);
        else
            draw();
    }
    void keyPress(QKeyEvent *e) override
    {
        if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
            finish(1);
        else if (e->key() == Qt::Key_Escape)
            finish(m_cancel ? 2 : 1);
    }
    void remove() override { shell().stage().remove(m_sprite); }

private:
    bool m_template = false;
    static QFont disclaimerFont()
    {
        QFont f = Fonts::font(Fonts::Arial);
        f.setPixelSize(14); // MS Sans Serif 10 pt: 16 px line pitch
        return f;
    }
    int hit(const QPoint &p) const
    {
        if (m_ok.contains(p))
            return 1;
        if (m_cancel && m_cancelRect.contains(p))
            return 2;
        return 0;
    }
    void finish(int result)
    {
        auto cb = m_result;
        shell().closeDialog(this);
        if (cb)
            cb(result);
    }
    void button(QPainter &p, const QRect &r, const QString &label, bool pressed, bool isDefault)
    {
        p.fillRect(r, QColor(192, 192, 192));
        p.setPen(pressed ? QColor(128, 128, 128) : Qt::white);
        p.drawLine(r.topLeft(), r.topRight());
        p.drawLine(r.topLeft(), r.bottomLeft());
        p.setPen(pressed ? Qt::white : QColor(64, 64, 64));
        p.drawLine(r.bottomLeft(), r.bottomRight());
        p.drawLine(r.topRight(), r.bottomRight());
        if (isDefault) {
            p.setPen(Qt::black);
            p.drawRect(r.adjusted(-1, -1, 0, 0));
        }
        p.setPen(Qt::black);
        p.drawText(r.translated(pressed ? 1 : 0, pressed ? 1 : 0), Qt::AlignCenter, label);
    }
    void draw()
    {
        QImage img(m_size, QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(192, 192, 192));
        QPainter p(&img);
        p.setPen(Qt::white);
        p.drawRect(QRect(QPoint(0, 0), m_size).adjusted(0, 0, -1, -1));
        p.fillRect(QRect(3, 3, m_size.width() - 6, 18), QColor(0, 0, 128));
        QFont bold = Fonts::font(Fonts::ArialBold);
        p.setFont(bold);
        p.setPen(Qt::white);
        p.drawText(QRect(8, 3, m_size.width() - 16, 18), Qt::AlignLeft | Qt::AlignVCenter, m_caption);
        p.drawImage(QPoint(0, 0), QImage());
        const QRect textArea(20, m_template ? 35 : 34, m_size.width() - 40, m_size.height() - 34 - 50);
        p.drawImage(textArea.topLeft(),
                    renderText(m_text, textArea.size(), m_template ? disclaimerFont() : Fonts::font(Fonts::Arial), Qt::black,
                                   (m_template ? Qt::AlignHCenter : Qt::AlignLeft) | Qt::AlignTop | Qt::TextWordWrap));
        p.setFont(Fonts::font(Fonts::Arial));
        button(p, m_ok, QStringLiteral("OK"), m_pressed == 1 && m_hover == 1, true);
        if (m_cancel)
            button(p, m_cancelRect, QStringLiteral("Cancel"), m_pressed == 2 && m_hover == 2, false);
        p.end();
        m_sprite->image = img;
        m_sprite->source = img.rect();
        shell().stage().touch();
    }

    std::function<void(int)> m_result;
    bool m_cancel;
    QSize m_size;
    QPoint m_origin;
    QString m_caption, m_text;
    QRect m_ok, m_cancelRect;
    SpritePtr m_sprite;
    int m_hover = 0, m_pressed = 0;
};

} // namespace

void showSystemMessage(Shell &shell, const QString &caption, const QString &text, bool withCancel, std::function<void(int)> result, const QSize &size)
{
    shell.openDialog(std::make_unique<SystemDialog>(shell, caption, text, withCancel, std::move(result), size));
}

void showAbout(Shell &shell, std::function<void()> onClosed)
{
    auto *d = new GraphicDialog(shell, 3023);
    d->addButton(1, QPoint(135, 283));
    d->setCancelResult(1);
    d->setOnButton([onClosed](int) {
        if (onClosed)
            onClosed();
    });
    d->open();
}

} // namespace dialogs

} // namespace qe
