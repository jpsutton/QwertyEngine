// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QDialog>

class QLabel;

// The window shown until the game files are known: drop the disc image (.iso) or the game folder
// on it, or pick one with a button. A disc image is copied (only the files the engine needs) into
// the application data folder; a folder is used where it is. The result is remembered by the
// caller, so this window appears only on the first run (or when asked for again).
class FirstRunWindow : public QDialog
{
    Q_OBJECT
public:
    // `initialPath`, when not empty, is handled as if it had been dropped as soon as the window shows.
    explicit FirstRunWindow(const QString &initialPath = QString(), QWidget *parent = nullptr);

    // The Run folder of the chosen game files, after the dialog was accepted.
    QString runDir() const { return m_runDir; }
    // Where a disc image's files are copied to.
    static QString importDir();

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dragLeaveEvent(QDragLeaveEvent *e) override;
    void dropEvent(QDropEvent *e) override;

private:
    void handlePath(const QString &path);
    void importImage(const QString &path);
    void chooseImage();
    void chooseFolder();
    void showError(const QString &text);
    void setHighlight(bool on);

    QLabel *m_drop = nullptr;
    QLabel *m_status = nullptr;
    QString m_runDir;
};
