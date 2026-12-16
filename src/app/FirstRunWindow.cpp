// SPDX-License-Identifier: GPL-3.0-or-later
#include "FirstRunWindow.h"

#include "res/GameImport.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QProgressDialog>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>

namespace {

const char *kDropIdle = "QLabel { border: 2px dashed #888; border-radius: 8px; padding: 16px; }";
const char *kDropActive = "QLabel { border: 2px dashed #2a7de1; border-radius: 8px; padding: 16px; background: rgba(42,125,225,40); }";

QString localPath(const QMimeData *mime)
{
    if (!mime || !mime->hasUrls())
        return QString();
    for (const QUrl &url : mime->urls()) {
        if (url.isLocalFile())
            return url.toLocalFile();
    }
    return QString();
}

} // namespace

FirstRunWindow::FirstRunWindow(const QString &initialPath, QWidget *parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("QwertyEngine - game files needed"));
    setAcceptDrops(true);
    setMinimumWidth(520);

    auto *layout = new QVBoxLayout(this);
    auto *intro = new QLabel(QStringLiteral("<b>QwertyEngine runs your own copy of the original courseware.</b><br>"
                                            "Nothing of it is included. Give the engine the game's disc image, or the folder "
                                            "where the game is installed. This window appears only once."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    m_drop = new QLabel(QStringLiteral("Drop the disc image (.iso)\nor the game folder here"), this);
    m_drop->setAlignment(Qt::AlignCenter);
    m_drop->setMinimumHeight(140);
    m_drop->setStyleSheet(QLatin1String(kDropIdle));
    layout->addWidget(m_drop, 1);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_status->setMinimumHeight(m_status->fontMetrics().height() * 2);
    layout->addWidget(m_status);

    auto *buttons = new QHBoxLayout;
    auto *image = new QPushButton(QStringLiteral("Choose disc image..."), this);
    auto *folder = new QPushButton(QStringLiteral("Choose folder..."), this);
    auto *quit = new QPushButton(QStringLiteral("Quit"), this);
    image->setDefault(true);
    buttons->addWidget(image);
    buttons->addWidget(folder);
    buttons->addStretch(1);
    buttons->addWidget(quit);
    layout->addLayout(buttons);
    connect(image, &QPushButton::clicked, this, &FirstRunWindow::chooseImage);
    connect(folder, &QPushButton::clicked, this, &FirstRunWindow::chooseFolder);
    connect(quit, &QPushButton::clicked, this, &QDialog::reject);

    if (!initialPath.isEmpty())
        QTimer::singleShot(0, this, [this, initialPath]() { handlePath(initialPath); });
}

QString FirstRunWindow::importDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/game");
}

void FirstRunWindow::dragEnterEvent(QDragEnterEvent *e)
{
    if (!localPath(e->mimeData()).isEmpty()) {
        e->acceptProposedAction();
        setHighlight(true);
    }
}

void FirstRunWindow::dragLeaveEvent(QDragLeaveEvent *e)
{
    setHighlight(false);
    QDialog::dragLeaveEvent(e);
}

void FirstRunWindow::dropEvent(QDropEvent *e)
{
    setHighlight(false);
    const QString path = localPath(e->mimeData());
    if (path.isEmpty())
        return;
    e->acceptProposedAction();
    // Let the drag source finish before the (possibly long) copy starts.
    QTimer::singleShot(0, this, [this, path]() { handlePath(path); });
}

void FirstRunWindow::setHighlight(bool on)
{
    m_drop->setStyleSheet(QLatin1String(on ? kDropActive : kDropIdle));
}

void FirstRunWindow::showError(const QString &text)
{
    m_status->setStyleSheet(QStringLiteral("color: #c0392b;"));
    m_status->setText(text);
}

void FirstRunWindow::handlePath(const QString &path)
{
    const QFileInfo info(path);
    if (info.isDir()) {
        const QString run = qe::findRunDir(path);
        if (run.isEmpty()) {
            showError(QStringLiteral("The game files (mavis.res) were not found in that folder."));
            return;
        }
        m_runDir = run;
        accept();
    } else if (info.isFile()) {
        importImage(path);
    } else {
        showError(QStringLiteral("That is neither a disc image nor a folder."));
    }
}

void FirstRunWindow::importImage(const QString &path)
{
    m_status->setStyleSheet(QString());
    m_status->setText(QStringLiteral("Copying the game files from the disc image..."));
    QProgressDialog progress(QStringLiteral("Copying the game files..."), QStringLiteral("Cancel"), 0, 1000, this);
    progress.setWindowTitle(windowTitle());
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setAutoClose(false);
    progress.setAutoReset(false);
    progress.setValue(0);
    int lastShown = -1;
    const qe::ImportResult result = qe::importDiscImage(path, importDir(), [&](quint64 done, quint64 total, const QString &name) {
        const int value = total ? int(done * 1000 / total) : 0;
        if (value != lastShown) {
            lastShown = value;
            progress.setValue(value);
            progress.setLabelText(QStringLiteral("Copying the game files...\n%1").arg(name));
            QApplication::processEvents();
        }
        return !progress.wasCanceled();
    });
    progress.close();
    if (result.runDir.isEmpty()) {
        if (result.error.isEmpty())
            m_status->setText(QStringLiteral("Cancelled."));
        else
            showError(result.error);
        return;
    }
    m_runDir = result.runDir;
    accept();
}

void FirstRunWindow::chooseImage()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Select the game's disc image"), QString(),
                                                      QStringLiteral("Disc images (*.iso *.img *.bin);;All files (*)"));
    if (!path.isEmpty())
        handlePath(path);
}

void FirstRunWindow::chooseFolder()
{
    const QString path = QFileDialog::getExistingDirectory(this, QStringLiteral("Select the folder with the game's files (it holds mavis.res)"));
    if (!path.isEmpty())
        handlePath(path);
}
