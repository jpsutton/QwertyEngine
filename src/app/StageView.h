// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "shell/Shell.h"

#include <QTimer>
#include <QWidget>

namespace qe {

// The window's client area: shows the shell's 640x480 stage scaled to fit and
// feeds it mouse and keyboard input in stage coordinates.
class StageView : public QWidget
{
    Q_OBJECT
public:
    explicit StageView(Shell &shell, QWidget *parent = nullptr);

    QSize sizeHint() const override { return QSize(Stage::kWidth, Stage::kHeight); }

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    bool focusNextPrevChild(bool) override { return false; } // Tab belongs to the shell
    bool event(QEvent *e) override;

private:
    QRect targetRect() const;
    QPoint toStage(const QPoint &p) const;
    void tick();

    Shell &m_shell;
    QTimer m_timer;
    QImage m_frame;
    quint64 m_generation = ~quint64(0);
};

} // namespace qe
