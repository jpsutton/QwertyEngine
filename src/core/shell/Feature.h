// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QKeyEvent>
#include <QObject>
#include <QPoint>
#include <QString>

namespace qe {

class Shell;

// A feature module: the interactive logic a screen script names with
// EXTENSION/FEATURE (lesson engine, a game, the login dialog, ...). The shell
// creates it when its screen is built, forwards input to it, and destroys it when
// the screen is left (spec 03 §7).
class Feature : public QObject
{
    Q_OBJECT
public:
    explicit Feature(Shell &shell, QObject *parent = nullptr);
    ~Feature() override;

    Shell &shell() const { return m_shell; }

    // Created and first drawn.
    virtual void start() {}
    // About to be destroyed (the screen is being left).
    virtual void shutdown() {}
    // A named action ran and this feature is current again (spec 03 §6.1).
    virtual void reactivated() {}

    // Pointer input in 640x480 stage coordinates. A press or release the feature
    // handles is not seen by the shell's own widgets (spec 03 §10.1).
    virtual bool mousePress(const QPoint &, Qt::MouseButton) { return false; }
    virtual bool mouseRelease(const QPoint &, Qt::MouseButton) { return false; }
    virtual void mouseMove(const QPoint &) {}
    virtual bool keyPress(QKeyEvent *) { return false; }
    virtual bool keyRelease(QKeyEvent *) { return false; }

    // A control-panel button was clicked; the return value, when not empty, is a
    // script or action to navigate to (spec 03 §8.5).
    virtual QString controlClicked(int /*controlId*/) { return QString(); }
    virtual void controlHover(int /*controlId*/) {}
    // A list box selection changed / was double-clicked, an edit field changed.
    virtual void listSelectionChanged(int /*controlId*/) {}
    virtual void listActivated(int /*controlId*/) {}
    virtual void editChanged(int /*controlId*/) {}

    // Once per idle pass of the shell.
    virtual void idle() {}
    // The PAUSE action or Esc.
    virtual void pause() {}
    // The application lost / regained the focus.
    virtual void applicationActivated(bool /*active*/) {}
    // STRINGTABLE id of the context help for a right click at `p`, or 0 for none
    // (the screen help is used then).
    virtual int helpStringAt(const QPoint &/*p*/) { return 0; }
    // A right click the feature wants to handle itself.
    virtual bool contextClick(const QPoint &/*p*/) { return false; }

private:
    Shell &m_shell;
};

} // namespace qe
