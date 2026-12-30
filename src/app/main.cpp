// SPDX-License-Identifier: GPL-3.0-or-later
#include "FirstRunWindow.h"
#include "StageView.h"

#include "qwertyengine/version.h"
#include "res/FileUtil.h"
#include "res/GameImport.h"
#include "session/Session.h"
#include "shell/Features.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <QSettings>

int main(int argc, char *argv[])
{
    // The AVI videos (Indeo 3) have no hardware decoder, but Qt's FFmpeg backend can still set up GPU decoding
    // and show a black picture when that fails; plain software decoding is all 320x240 needs.
    if (!qEnvironmentVariableIsSet("QT_FFMPEG_DECODING_HW_DEVICE_TYPES"))
        qputenv("QT_FFMPEG_DECODING_HW_DEVICE_TYPES", "none");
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
                                    QStringLiteral("Folder holding the original game's .res files, or its disc image (.iso)."), QStringLiteral("path"));
    QCommandLineOption setupOption(QStringLiteral("setup"),
                                   QStringLiteral("Show the first-run window again to choose other game files."));
    QCommandLineOption userDirOption(QStringLiteral("user-dir"),
                                     QStringLiteral("Folder for user records (default: the application data folder)."),
                                     QStringLiteral("dir"));
    parser.addOption(runDirOption);
    parser.addOption(userDirOption);
    parser.addOption(setupOption);
    parser.process(app);

    QSettings settings;
    // The game files: given on the command line (a folder or a disc image), else the choice saved by an
    // earlier run. Without either, the first-run window asks for them once.
    const QString given = parser.value(runDirOption);
    QString runDir = qe::findRunDir(given); // empty for a disc image: the window copies it
    if (runDir.isEmpty() && given.isEmpty() && !parser.isSet(setupOption))
        runDir = qe::findRunDir(settings.value(QStringLiteral("runDir")).toString());
    if (runDir.isEmpty()) {
        FirstRunWindow window(given);
        if (window.exec() != QDialog::Accepted)
            return 1;
        runDir = window.runDir();
    }
    settings.setValue(QStringLiteral("runDir"), runDir);

    qe::GameInstall install;
    if (parser.isSet(userDirOption))
        install.setUserDir(parser.value(userDirOption));
    QString error;
    if (!install.open(runDir, &error)) {
        QMessageBox::critical(nullptr, QStringLiteral("QwertyEngine"), error);
        settings.remove(QStringLiteral("runDir")); // the next start asks for the game files again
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
