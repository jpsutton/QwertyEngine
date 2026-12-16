// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/LessonDialogs.h"

#include "session/Session.h"
#include "shell/Controls.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"
#include "users/CustomLessons.h"

#include <QFile>

#include <memory>

namespace qe {

namespace {

struct Chooser {
    Shell *shell = nullptr;
    GraphicDialog *dlg = nullptr;
    std::unique_ptr<ListBox> list;
    QList<LessonRecord> items;
    QStringList titles;
    int descText = -1, helpText = -1, labelText = -1;
    std::function<QString(const LessonRecord &)> label; // label 1174 above the list (custom chooser)
    std::function<QString(const LessonRecord &)> describe;
    QRect listRect;
    int defaultHelp = 0, listHelp = 0, startHelp = 0, cancelHelp = 0;
    int startId = 1139;
    std::function<void(int)> onStart;      // chosen index
    std::function<void()> onOpenOther;
    std::function<void()> onCancel;
};

void setHelp(Chooser &c, int stringId)
{
    if (c.helpText >= 0)
        c.dlg->setText(c.helpText, stringId ? c.shell->str(stringId) : QString());
}

void updateSelection(Chooser &c)
{
    const int row = c.list ? c.list->currentRow() : -1;
    c.dlg->setText(c.descText, row >= 0 && row < c.items.size() ? c.describe(c.items[row]) : QString());
    if (c.labelText >= 0)
        c.dlg->setText(c.labelText, row >= 0 && row < c.items.size() ? c.label(c.items[row]) : QString());
}

std::shared_ptr<Chooser> buildChooser(Shell &shell, int board, const QRect &listRect, const QRect &descRect, int descFlags, const QRect &helpRect,
                                      const QPoint &startPos, const QPoint &cancelPos, const QPoint *openPos, int startId = 1139)
{
    auto c = std::make_shared<Chooser>();
    c->startId = startId;
    c->shell = &shell;
    auto *d = new GraphicDialog(shell, board);
    c->dlg = d;
    d->setCloseOnButton(false);
    d->setCancelResult(2);
    c->listRect = listRect;
    const QFont font = Fonts::font(Fonts::Dialog);
    c->descText = d->addText(descRect, QString(), font, Qt::black, descFlags | Qt::TextWordWrap);
    if (!helpRect.isEmpty())
        c->helpText = d->addText(helpRect, QString(), font, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
    d->addButton(2, cancelPos);
    if (openPos)
        d->addButton(1169, *openPos);
    d->addButton(c->startId, startPos);
    return c;
}

void finish(const std::shared_ptr<Chooser> &c)
{
    Shell &sh = *c->shell;
    c->dlg->setOnButton([c](int id) {
        if (id == 2) {
            c->list.reset();
            c->dlg->close(2);
            if (c->onCancel)
                c->onCancel();
        } else if (id == 1169) {
            c->list.reset();
            c->dlg->close(0);
            if (c->onOpenOther)
                c->onOpenOther();
        } else {
            const int row = c->list ? c->list->currentRow() : -1;
            if (row < 0 || row >= c->items.size())
                return;
            c->list.reset();
            c->dlg->close(0);
            c->onStart(row);
        }
    });
    c->dlg->setOnHover([c](int id) {
        int h = c->defaultHelp;
        if (id == c->startId)
            h = c->startHelp;
        else if (id == 2)
            h = c->cancelHelp;
        setHelp(*c, h);
    });
    c->dlg->moveHook = [c](const QPoint &p) {
        if (c->list && c->list->mouseMove(p))
            return true;
        if (c->list && c->list->rect().contains(p))
            setHelp(*c, c->listHelp);
        return false;
    };
    c->dlg->pressHook = [c](const QPoint &p, Qt::MouseButton b) { return c->list && c->list->mousePress(p, b, c->shell->now()); };
    c->dlg->releaseHook = [c](const QPoint &p) { return c->list && c->list->mouseRelease(p); };
    c->dlg->setOnKey([c](QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape) {
            c->list.reset();
            c->dlg->close(2);
            if (c->onCancel)
                c->onCancel();
            return true;
        }
        if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && c->list && c->list->currentRow() >= 0) {
            const int row = c->list->currentRow();
            c->list.reset();
            c->dlg->close(0);
            c->onStart(row);
            return true;
        }
        return c->list && c->list->keyPress(e);
    });
    c->dlg->removeHook = [c]() { c->list.reset(); };

    // The list.
    c->list = std::make_unique<ListBox>(sh.assets(), sh.stage(), 2217, c->listRect.translated(c->dlg->origin()), false, 20, 1003);
    c->list->setItems(c->titles);
    c->list->onSelectionChanged = [c]() { updateSelection(*c); };
    c->list->onActivated = [c]() {
        const int row = c->list ? c->list->currentRow() : -1;
        if (row < 0 || row >= c->items.size())
            return;
        c->list.reset();
        c->dlg->close(0);
        c->onStart(row);
    };
    if (!c->items.isEmpty())
        c->list->setCurrentRow(0, true);
    else
        c->dlg->setButtonEnabled(c->startId, false);
    setHelp(*c, c->defaultHelp);
    c->dlg->open();
}

} // namespace

void openHistoryDialog(Shell &shell, std::function<void(const LessonRecord &)> onStart)
{
    Session *se = shell.session();
    if (!se)
        return;
    const QPoint start(290, 380), cancel(415, 380);
    auto c = buildChooser(shell, 3011, QRect(32, 100, 192, 80), QRect(310, 85, 165, 175), Qt::AlignLeft | Qt::AlignTop, QRect(46, 301, 419, 64), start,
                          cancel, nullptr);
    c->items = se->user().recent;
    for (const LessonRecord &r : std::as_const(c->items))
        c->titles << (r.title.isEmpty() ? shell.str(41235) : r.title);
    c->describe = [](const LessonRecord &r) { return r.description; };
    c->defaultHelp = 7508;
    c->listHelp = 7509;
    c->startHelp = 7510;
    c->cancelHelp = 1369;
    c->onStart = [c, onStart](int row) { onStart(c->items[row]); };
    if (shell.prefs().voice && !shell.onceKeySet(QStringLiteral("PreviousLesson"))) {
        shell.setOnceKey(QStringLiteral("PreviousLesson"));
        shell.playVoiceId(3378);
    }
    finish(c);
}

void openCustomDialog(Shell &shell, bool speedTest, std::function<void(const LessonRecord &)> onChosen, std::function<void()> onCancel)
{
    Session *se = shell.session();
    if (!se)
        return;
    const int mode = se->mode();
    const QList<CustomFile> files = listCustomLessons(se->store().customDir(), mode);
    const QPoint start(284, 385), cancel(418, 385), open(60, 335);
    auto c = buildChooser(shell, speedTest ? 13115 : 3013, QRect(23, 118, 200, 210), QRect(260, 96, 215, 226), Qt::AlignLeft | Qt::AlignVCenter, QRect(),
                          start, cancel, speedTest ? nullptr : &open, speedTest ? 1 : 1139);
    for (const CustomFile &f : files) {
        if (speedTest && f.lesson.lessonType != 11)
            continue;
        c->items << f.lesson;
        c->titles << f.lesson.title;
    }
    // Label 1174: the selected row's title, centred in its box (spec 08 §5.7). Description 1176: the description, two LF,
    // then the text; every CR, LF or CR LF ends a line.
    c->labelText = c->dlg->addText(QRect(23, 96, 199, 20), QString(), Fonts::font(Fonts::Dialog), Qt::black,
                                   Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap);
    c->label = [](const LessonRecord &r) { return r.title; };
    c->describe = [](const LessonRecord &r) {
        QString t = r.description + QStringLiteral("\n\n") + r.text;
        t.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n'));
        return t;
    };
    c->onStart = [c, onChosen](int row) { onChosen(c->items[row]); };
    c->onCancel = std::move(onCancel);
    c->onOpenOther = [&shell, mode, onChosen]() {
        const QString ext = customExtension(mode);
        const QString path = shell.chooseFile(shell.str(40), QStringLiteral("*.") + ext, false);
        if (path.isEmpty())
            return;
        QFile f(path);
        LessonRecord l;
        if (f.open(QIODevice::ReadOnly) && readLessonFile(f.readAll(), &l))
            onChosen(l);
    };
    if (shell.prefs().voice) {
        if (speedTest) {
            if (!shell.onceKeySet(QStringLiteral("CustomSpeedTest"))) {
                shell.setOnceKey(QStringLiteral("CustomSpeedTest"));
                shell.playVoice(QStringLiteral("spcust0%1").arg(se->rng().range(1, 3)));
            }
        } else if (!shell.onceKeySet(QStringLiteral("CustomSelectDlg"))) {
            shell.setOnceKey(QStringLiteral("CustomSelectDlg"));
            shell.playVoiceId(3377);
        }
    }
    finish(c);
}

void openUndeleteDialog(Shell &shell, std::function<void()> done)
{
    Session *se = shell.session();
    if (!se)
        return;
    const int mode = se->mode();
    struct S {
        QList<CustomFile> files;
        QStringList restore;
        std::unique_ptr<ListBox> list;
        GraphicDialog *dlg = nullptr;
    };
    auto s = std::make_shared<S>();
    s->files = listCustomLessons(se->store().toDeleteDir(), mode);
    auto *d = new GraphicDialog(shell, 11504);
    s->dlg = d;
    d->setCloseOnButton(false);
    d->setCancelResult(2082);
    d->addButton(2081, QPoint(205, 225));
    d->addButton(2082, QPoint(330, 225));
    s->list = std::make_unique<ListBox>(shell.assets(), shell.stage(), 2080, QRect(QPoint(125, 130), QSize(189, 100)).translated(d->origin()), false, 20, 1003);
    auto refill = [s]() {
        QStringList titles;
        for (const CustomFile &f : std::as_const(s->files))
            titles << f.lesson.title;
        s->list->setItems(titles);
        if (!titles.isEmpty())
            s->list->setCurrentRow(0);
        s->dlg->setButtonEnabled(2081, !titles.isEmpty());
    };
    refill();
    auto closeAll = [&shell, s, done, se]() {
        s->list.reset();
        s->dlg->close(0);
        for (const QString &name : std::as_const(s->restore))
            undeleteCustomLesson(se->store(), name);
        if (done)
            done();
    };
    d->setOnButton([s, refill, closeAll](int id) {
        if (id == 2081) {
            const int row = s->list->currentRow();
            if (row >= 0 && row < s->files.size()) {
                s->restore << s->files[row].fileName;
                s->files.removeAt(row);
                refill();
            }
        } else {
            closeAll();
        }
    });
    d->pressHook = [s, &shell](const QPoint &p, Qt::MouseButton b) { return s->list && s->list->mousePress(p, b, shell.now()); };
    d->releaseHook = [s](const QPoint &p) { return s->list && s->list->mouseRelease(p); };
    d->moveHook = [s](const QPoint &p) { return s->list && s->list->mouseMove(p); };
    d->setOnKey([s, closeAll](QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape) {
            closeAll();
            return true;
        }
        return s->list && s->list->keyPress(e);
    });
    d->removeHook = [s]() { s->list.reset(); };
    d->open();
}

} // namespace qe
