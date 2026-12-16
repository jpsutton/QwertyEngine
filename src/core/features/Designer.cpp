// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/Designer.h"

#include "features/CustomWizard.h"
#include "features/LessonDialogs.h"
#include "lessons/CFormat.h"
#include "session/Session.h"
#include "shell/Controls.h"
#include "shell/Feature.h"
#include "shell/Shell.h"
#include "users/CustomLessons.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace qe {

namespace {

class LessonDesigner : public Feature
{
public:
    explicit LessonDesigner(Shell &s) : Feature(s), m_session(*s.session()) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setBackground(11000);
        sh.setAppMode(3);
        sh.applyCommonFeatureState();
        sh.setElement(QStringLiteral("IDC_TO_PROGRESS"), ButtonOp::Disable); // disabled on the designer screen (round-6 LD-M)
        sh.setControlFocus(12000);                                          // CREATE is drawn focused on entry (LD-F)
        refresh(QString());
        if (sh.prefs().voice) {
            if (!sh.onceKeySet(QStringLiteral("CustLessIntro"))) {
                sh.setOnceKey(QStringLiteral("CustLessIntro"));
                sh.playVoice(m_session.rng().range(0, 1) ? QStringLiteral("mcld01") : QStringLiteral("mcld02"));
            } else if (!sh.onceKeySet(QStringLiteral("CustLessRentry"))) {
                sh.setOnceKey(QStringLiteral("CustLessRentry"));
                sh.playVoice(QStringLiteral("mcld03"));
            }
        }
    }

    QString controlClicked(int id) override
    {
        switch (id) {
        case 12000: create(); break;
        case 12001: startSelected(); break;
        case 12002: editSelected(); break;
        case 12003: importLesson(); break;
        case 12004: exportLesson(); break;
        case 12005: deleteSelected(); break;
        case 12006: openUndeleteDialog(shell(), [this]() { refresh(QString()); }); break;
        default: break;
        }
        return QString();
    }

    void listSelectionChanged(int id) override
    {
        if (id == 1175)
            showDescription();
    }

    void listActivated(int id) override
    {
        if (id == 1175)
            startSelected();
    }

private:
    int mode() const { return m_session.mode(); }
    QString dir() const { return m_session.store().customDir(); }

    int selectedRow() const
    {
        ListBox *l = shell().listBox(1175);
        return l ? l->currentRow() : -1;
    }
    // The file behind a list row (the list is sorted, `m_files` follows the same order).
    const CustomFile *selected() const
    {
        ListBox *l = shell().listBox(1175);
        if (!l)
            return nullptr;
        const QString title = l->itemText(l->currentRow());
        // Titles are not unique: map by the row's position among equal titles.
        int nth = 0;
        for (int i = 0; i < l->currentRow(); ++i)
            if (l->itemText(i) == title)
                ++nth;
        for (const CustomFile &f : m_files) {
            if (f.lesson.title == title && nth-- == 0)
                return &f;
        }
        return nullptr;
    }

    void refresh(const QString &selectFile)
    {
        Shell &sh = shell();
        m_files = listCustomLessons(dir(), mode());
        // The list is sorted by the list box; keep `m_files` in sorted order too.
        std::stable_sort(m_files.begin(), m_files.end(), [](const CustomFile &a, const CustomFile &b) {
            return QString::compare(a.lesson.title, b.lesson.title, Qt::CaseInsensitive) < 0;
        });
        ListBox *l = sh.listBox(1175);
        int row = 0;
        if (l) {
            QStringList titles;
            for (const CustomFile &f : std::as_const(m_files))
                titles << f.lesson.title;
            l->setItems(titles);
            for (int i = 0; i < m_files.size(); ++i)
                if (m_files[i].fileName == selectFile)
                    row = i;
            if (!m_files.isEmpty())
                l->setCurrentRow(row, true);
        }
        const bool any = !m_files.isEmpty();
        for (int id : {12001, 12002, 12004, 12005})
            sh.setControl(id, any ? ButtonOp::Enable : ButtonOp::Disable);
        const bool deleted = !listCustomLessons(m_session.store().toDeleteDir(), mode()).isEmpty();
        sh.setControl(12006, deleted ? ButtonOp::Enable : ButtonOp::Disable);
        showDescription();
    }

    void showDescription()
    {
        const CustomFile *f = selected();
        // Label 1174 shows the selected lesson's title; 1176 its description, a blank line and the
        // beginning of the lesson text (round-5 report LD2/LD3).
        if (TextBox *label = shell().textBox(1174))
            label->setText(f ? f->lesson.title : QString());
        TextBox *t = shell().textBox(1176);
        if (!t)
            return;
        t->setText(f ? f->lesson.description + QStringLiteral("\n\n") + f->lesson.text : QString());
    }

    void create()
    {
        openCustomWizard(shell(), nullptr, [this](const QString &file) { refresh(file); });
    }

    void editSelected()
    {
        const CustomFile *f = selected();
        if (!f)
            return;
        const CustomFile copy = *f;
        openCustomWizard(shell(), &copy, [this](const QString &file) { refresh(file); });
    }

    void startSelected()
    {
        const CustomFile *f = selected();
        if (!f)
            return;
        Shell &sh = shell();
        m_session.pendingLesson = f->lesson;
        m_session.pendingReplay = false;
        static const QHash<int, QString> games = {{4, "mvCham.fsc"}, {5, "mvFly.fsc"}, {6, "mvRace.fsc"}, {7, "mvSub.fsc"},
                                                  {8, "mvGroc.fsc"}, {9, "mvSpace.fsc"}, {12, "mvPeng.fsc"}, {13, "mvCreLab.fsc"}};
        const int type = f->lesson.lessonType;
        if (games.contains(type))
            sh.navigate(games.value(type));
        else if (type == 11)
            sh.navigate(QStringLiteral("mvSpeedTst.fsc"));
        else
            sh.navigate(QStringLiteral("mvLesson.fsc"));
    }

    void deleteSelected()
    {
        const CustomFile *f = selected();
        if (!f)
            return;
        Shell &sh = shell();
        const QString name = f->fileName;
        sh.showMessage(sh.str(7513), {6, 7}, [this, name](int id) {
            if (id != 6)
                return;
            Shell &s2 = shell();
            QString error;
            if (!deleteCustomLesson(m_session.store(), name, &error))
                s2.showMessage(s2.str(41250) + name, {1}, {});
            refresh(QString());
        }, 7); // the confirmation opens with NO focused (round-6 LD8c)
    }

    void importLesson()
    {
        Shell &sh = shell();
        const QString ext = customExtension(mode());
        const QString path = sh.chooseFile(sh.str(40), QStringLiteral("*.") + ext, false);
        if (path.isEmpty())
            return;
        if (QFileInfo(path).suffix().compare(ext, Qt::CaseInsensitive) != 0) {
            sh.showMessage(formatC(sh.str(39), {ext}), {1}, {});
            return;
        }
        const QString name = QFileInfo(path).fileName();
        for (const CustomFile &f : std::as_const(m_files)) {
            if (f.fileName.compare(name, Qt::CaseInsensitive) == 0) {
                refresh(f.fileName);
                return;
            }
        }
        QFile f(path);
        LessonRecord l;
        if (!f.open(QIODevice::ReadOnly) || !readLessonFile(f.readAll(), &l))
            return;
        const QString file = newCustomFileName(dir(), QDateTime::currentDateTime(), mode());
        QString error;
        if (file.isEmpty() || !saveCustomLesson(dir(), file, l, &error)) {
            sh.showMessage(sh.str(41226) + dir(), {1}, {});
            return;
        }
        refresh(file);
    }

    void exportLesson()
    {
        const CustomFile *f = selected();
        if (!f)
            return;
        Shell &sh = shell();
        const QString ext = customExtension(mode());
        const QString path = sh.chooseFile(sh.str(41), QStringLiteral("*.") + ext, true, defaultExportName(f->lesson.title, mode()));
        if (path.isEmpty())
            return;
        if (QFileInfo(path).suffix().compare(ext, Qt::CaseInsensitive) != 0) {
            sh.showMessage(formatC(sh.str(39), {ext}), {1}, {});
            return;
        }
        QFile out(path);
        if (out.open(QIODevice::WriteOnly | QIODevice::Truncate))
            out.write(writeLessonFile(f->lesson));
    }

    Session &m_session;
    QList<CustomFile> m_files;
};

} // namespace

Feature *createLessonDesigner(Shell &shell) { return new LessonDesigner(shell); }

} // namespace qe
