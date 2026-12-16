// SPDX-License-Identifier: GPL-3.0-or-later
#include "StageView.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

namespace qe {

StageView::StageView(Shell &shell, QWidget *parent) : QWidget(parent), m_shell(shell)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);
    // One timer drives the shell's idle pass and repaints when the stage changed.
    m_timer.setInterval(15);
    connect(&m_timer, &QTimer::timeout, this, &StageView::tick);
    m_timer.start();
    connect(&shell, &Shell::cursorShapeChanged, this, [this](Qt::CursorShape c) { setCursor(c); });
    connect(&shell, &Shell::warpCursorRequested, this, [this](const QPoint &stagePos) {
        const QRect r = targetRect();
        const QPoint local(r.left() + stagePos.x() * r.width() / Stage::kWidth, r.top() + stagePos.y() * r.height() / Stage::kHeight);
        QCursor::setPos(mapToGlobal(local));
    });
}

void StageView::tick()
{
    m_shell.idle();
    if (m_shell.stage().generation() != m_generation)
        update();
}

QRect StageView::targetRect() const
{
    // The largest 4:3 rectangle that fits, centred.
    const QSize s = size();
    int w = s.width();
    int h = w * Stage::kHeight / Stage::kWidth;
    if (h > s.height()) {
        h = s.height();
        w = h * Stage::kWidth / Stage::kHeight;
    }
    return QRect((s.width() - w) / 2, (s.height() - h) / 2, w, h);
}

QPoint StageView::toStage(const QPoint &p) const
{
    const QRect r = targetRect();
    if (r.width() <= 0 || r.height() <= 0)
        return QPoint(-1, -1);
    return QPoint((p.x() - r.left()) * Stage::kWidth / r.width(), (p.y() - r.top()) * Stage::kHeight / r.height());
}

void StageView::paintEvent(QPaintEvent *)
{
    if (m_shell.stage().generation() != m_generation || m_frame.isNull()) {
        m_generation = m_shell.stage().generation();
        m_frame = m_shell.stage().render();
    }
    QPainter p(this);
    p.fillRect(rect(), Qt::black);
    const QRect r = targetRect();
    p.setRenderHint(QPainter::SmoothPixmapTransform, r.width() % Stage::kWidth != 0);
    p.drawImage(r, m_frame);
}

void StageView::mouseMoveEvent(QMouseEvent *e)
{
    m_shell.mouseMove(toStage(e->position().toPoint()));
}

void StageView::mousePressEvent(QMouseEvent *e)
{
    m_shell.mousePress(toStage(e->position().toPoint()), e->button());
}

void StageView::mouseReleaseEvent(QMouseEvent *e)
{
    m_shell.mouseRelease(toStage(e->position().toPoint()), e->button());
}

void StageView::wheelEvent(QWheelEvent *e)
{
    Q_UNUSED(e)
}

void StageView::keyPressEvent(QKeyEvent *e)
{
    m_shell.keyPress(e);
}

void StageView::keyReleaseEvent(QKeyEvent *e)
{
    m_shell.keyRelease(e);
}

bool StageView::event(QEvent *e)
{
    if (e->type() == QEvent::WindowActivate)
        m_shell.setApplicationActive(true);
    else if (e->type() == QEvent::WindowDeactivate)
        m_shell.setApplicationActive(false);
    return QWidget::event(e);
}

} // namespace qe
