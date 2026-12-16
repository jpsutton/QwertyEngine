// SPDX-License-Identifier: GPL-3.0-or-later
#include "qwertyengine/version.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QLabel>
#include <QMainWindow>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("QwertyEngine"));
    QApplication::setApplicationVersion(QLatin1StringView(qe::kVersion));
    QApplication::setOrganizationDomain(QStringLiteral("jpsutton.github.io"));
    QApplication::setDesktopFileName(QStringLiteral("io.github.jpsutton.QwertyEngine"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("A typing-tutor engine"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(app);

    QMainWindow window;
    window.setWindowTitle(qe::versionString());
    auto *label = new QLabel(qe::versionString(), &window);
    label->setAlignment(Qt::AlignCenter);
    window.setCentralWidget(label);
    window.resize(800, 600);
    window.show();

    return QApplication::exec();
}
