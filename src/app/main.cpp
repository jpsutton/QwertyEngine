// SPDX-License-Identifier: GPL-3.0-or-later
#include "StageView.h"

#include "qwertyengine/version.h"
#include "res/FileUtil.h"
#include "session/Session.h"
#include "shell/Features.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <QSettings>

namespace {

// The folder with the resource containers: the one given, or a `Run` folder inside it.
QString findRunDir(const QString &path)
{
    for (const QString &rel : {QString(), QStringLiteral("Run"), QStringLiteral("run")}) {
        const QString dir = rel.isEmpty() ? path : qe::resolveCaseInsensitive(path, rel);
        if (!dir.isEmpty() && !qe::resolveCaseInsensitive(dir, QStringLiteral("mavis.res")).isEmpty())
            return dir;
    }
    return QString();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("QwertyEngine"));
    QApplication::setApplicationVersion(QLatin1StringView(qe::kVersion));
    QApplication::setOrganizationDomain(QStringLiteral("jpsutton.github.io"));
    QApplication::setDesktopFileName(QStringLiteral("io.github.jpsutton.QwertyEngine"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("A typing-tutor engine that runs a user's own copy of the original courseware"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption runDirOption(QStringList{QStringLiteral("run-dir"), QStringLiteral("r")},
                                    QStringLiteral("Folder holding the original game's .res files."), QStringLiteral("dir"));
    QCommandLineOption userDirOption(QStringLiteral("user-dir"),
                                     QStringLiteral("Folder for user records (default: the application data folder)."),
                                     QStringLiteral("dir"));
    parser.addOption(runDirOption);
    parser.addOption(userDirOption);
    parser.process(app);

    QSettings settings;
    QString runDir = findRunDir(parser.value(runDirOption));
    if (runDir.isEmpty())
        runDir = findRunDir(settings.value(QStringLiteral("runDir")).toString());
    while (runDir.isEmpty()) {
        const QString picked = QFileDialog::getExistingDirectory(
            nullptr, QStringLiteral("Select the folder with the original game's files (it holds mavis.res)"));
        if (picked.isEmpty())
            return 1;
        runDir = findRunDir(picked);
        if (runDir.isEmpty())
            QMessageBox::warning(nullptr, QStringLiteral("QwertyEngine"), QStringLiteral("mavis.res was not found in that folder."));
    }
    settings.setValue(QStringLiteral("runDir"), runDir);

    qe::GameInstall install;
    if (parser.isSet(userDirOption))
        install.setUserDir(parser.value(userDirOption));
    QString error;
    if (!install.open(runDir, &error)) {
        QMessageBox::critical(nullptr, QStringLiteral("QwertyEngine"), error);
        return 1;
    }

    qe::AudioEngine audio;
    audio.open();
    qe::Session session(install);
    qe::Shell shell(install, audio);
    shell.setSession(&session);
    shell.setFileChooser([](const QString &title, const QString &filter, bool save, const QString &defaultName) {
        return save ? QFileDialog::getSaveFileName(nullptr, title, defaultName, filter)
                    : QFileDialog::getOpenFileName(nullptr, title, defaultName, filter); // an open dialog starts in `defaultName`
    });
    qe::registerFeatures(shell);

    QMainWindow window;
    window.setWindowTitle(install.str(36).section(QLatin1Char('\n'), 0, 0).isEmpty()
                              ? QStringLiteral("Mavis Beacon Teaches Typing")
                              : install.str(36).section(QLatin1Char('\n'), 0, 0));
    auto *view = new qe::StageView(shell);
    window.setCentralWidget(view);
    // The client area is the 640x480 stage drawn 1:1 (spec 03 §4); the original's 644x484 is its outer size.
    view->setMinimumSize(640, 480);
    window.resize(640, 480);
    QObject::connect(&shell, &qe::Shell::quitRequested, &app, &QApplication::quit);
    QObject::connect(&shell, &qe::Shell::minimizeRequested, &window, &QWidget::showMinimized);
    window.show();
    view->setFocus();

    shell.start();
    return QApplication::exec();
}
