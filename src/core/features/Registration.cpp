// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/Registration.h"

#include "session/Session.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QFontMetrics>

#include <memory>

namespace qe {

namespace {

constexpr int kPageX = 10, kPageY = 35;
const QPoint kOrigin(kPageX, kPageY);

struct State {
    int page = 0;
    QString name;
    int age = -1;
    int keyboard = -1;
    int mode = -1;
    int goal = 0;
    std::function<void(bool)> done;
    GraphicDialog *dlg = nullptr;
    Shell *shell = nullptr;
    QString placeholder;
    bool inNameChange = false; // guards the name edit's change callback against re-entry
    bool closed = false;
};

int boardFor(int page)
{
    switch (page) {
    case 0: return 124;
    case 1: return 109;
    case 5: return 130;
    case 6: return 12509;
    default: return 114;
    }
}

int pictureFor(int page)
{
    static const int ids[] = {0, 63652, 63654, 63655, 63656, 63653, 0};
    return ids[page];
}

QRect pageRect(int x, int y, int w, int h)
{
    return QRect(QPoint(x, y) + kOrigin, QSize(w, h));
}

int minGoal(int age, int mode)
{
    static const int wpm[3] = {25, 35, 40};
    static const int kpm[3] = {100, 135, 140};
    return (mode == 1 ? kpm : wpm)[qBound(0, age, 2)];
}

bool pageComplete(const State &s)
{
    switch (s.page) {
    case 1: return !s.name.trimmed().isEmpty() && s.name != s.placeholder;
    case 2: return s.age >= 0;
    case 3: return s.keyboard >= 0;
    case 4: return s.mode >= 0;
    case 5: return s.goal > 0;
    default: return true;
    }
}

void showPage(const std::shared_ptr<State> &s);

void finish(const std::shared_ptr<State> &s)
{
    Session &session = *s->shell->session();
    UserRecord &r = session.user();
    r.user.ageGroup = quint16(s->age < 0 ? 2 : s->age);
    r.user.keyboardStyle = quint16(s->keyboard < 0 ? 0 : s->keyboard);
    r.settings.typingMode = quint16(s->mode < 0 ? 0 : s->mode);
    const int mode = r.settings.typingMode;
    const int goal = s->goal > 0 ? s->goal : minGoal(r.user.ageGroup, mode);
    // The goal is stored for the chosen mode; the other mode gets its age default.
    r.user.mode[size_t(mode)].userGoal = quint16(goal);
    r.user.mode[size_t(1 - mode)].userGoal = quint16(minGoal(r.user.ageGroup, 1 - mode));
    r.user.fullName = s->name.trimmed();
    session.refreshRequirements();
    s->closed = true;
    s->dlg->close(1);
    s->done(true);
}

void useDefaults(const std::shared_ptr<State> &s)
{
    // A Mavis-says box asks first (spec 05 §5.3, 08 §5.8 style 8).
    if (s->shell->prefs().voice)
        s->shell->playVoiceId(s->shell->session()->rng().range(3738, 3739));
    s->shell->showMessage(s->shell->str(84), {1114, 12513}, [s](int result) {
        if (result != 1)
            return;
        if (s->name.trimmed().isEmpty() || s->name == s->placeholder)
            return;
        if (s->age < 0)
            s->age = 2;
        if (s->keyboard < 0)
            s->keyboard = 0;
        if (s->mode < 0)
            s->mode = 0;
        if (s->goal <= 0)
            s->goal = minGoal(s->age, s->mode);
        finish(s);
    });
}

bool leavePage(const std::shared_ptr<State> &s)
{
    Shell &shell = *s->shell;
    if (s->page == 1) {
        const QString name = s->name.trimmed();
        if (!UserStore::validName(name)) {
            shell.showMessage(shell.str(63692));
            return false;
        }
        if (shell.session()->store().exists(name)) {
            shell.showMessage(shell.str(75));
            return false;
        }
        s->name = name;
    }
    if (s->page == 5) {
        const int min = minGoal(s->age, s->mode);
        if (s->goal < min) {
            QString msg = shell.install().exeText("Please enter a goal speed of at least",
                                                  QStringLiteral("Please enter a goal speed of at least %d"));
            dialogs::showSystemMessage(shell, shell.str(36).section(QLatin1Char('\n'), 0, 0), msg.replace(QStringLiteral("%d"), QString::number(min)), false, {}, QSize(300, 130));
            return false;
        }
    }
    return true;
}

void showPage(const std::shared_ptr<State> &s)
{
    GraphicDialog *d = s->dlg;
    Shell &shell = *s->shell;
    d->clearPage();
    d->setBoard(boardFor(s->page));
    const QFont large = Fonts::font(Fonts::DialogLarge);
    QFont sans = Fonts::font(Fonts::Arial);
    sans.setPixelSize(11);
    const int page = s->page;

    // Side picture at (50,40) page-relative, index 0 transparent.
    if (const int pic = pictureFor(page)) {
        const Bitmap bm = shell.assets().mavis(pic);
        if (!bm.isNull()) {
            const SpritePtr sp = makeBitmapSprite(bm, shell.stage().palette());
            d->addImage(sp->image, QPoint(50, 40) + kOrigin);
        }
    }

    // Text panel 1027 (spec 05-1 §5.3): serif slot 2, black, each wrapped line centred, the
    // block centred vertically; a block taller than the panel starts at the top and is clipped.
    auto hint = [&](int stringId) {
        const QFont serif = Fonts::font(Fonts::Dialog);
        const QString text = shell.str(stringId);
        const QRect area = pageRect(31, 278, 430, 43);
        const QRect measured = QFontMetrics(serif).boundingRect(QRect(0, 0, area.width(), 10000), Qt::AlignHCenter | Qt::TextWordWrap, text);
        const int v = measured.height() > area.height() ? Qt::AlignTop : Qt::AlignVCenter;
        d->addText(area, text, serif, Qt::black, Qt::AlignHCenter | v | Qt::TextWordWrap);
    };
    auto choice = [&](int promptId, int helpId, const QList<int> &optionIds, int *value, int radioBase) {
        d->addText(pageRect(216, 46, 216, 109), shell.str(promptId), large, Qt::black, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap);
        static const int radioIds[3] = {1326, 1327, 1328};
        static const int ys[3] = {166, 187, 206};
        for (int i = 0; i < optionIds.size(); ++i) {
            d->addRadio(radioIds[i], QPoint(287, ys[i]) + kOrigin);
            d->setChecked(radioIds[i], *value == i);
            d->addText(pageRect(317, ys[i], 141, 21), shell.str(optionIds[i]), sans, Qt::black, Qt::AlignLeft | Qt::AlignTop);
        }
        hint(helpId);
        (void)radioBase;
    };

    switch (page) {
    case 0:
        hint(41327);
        break;
    case 1: {
        d->addText(pageRect(222, 47, 192, 128), shell.str(41317), large, Qt::black, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap);
        EditBox *e = d->addEdit(1026, pageRect(222, 187, 192, 29));
        e->setFont(large);
        e->setCentered(true);
        e->setMaxLength(60);
        e->setText(s->name.isEmpty() ? s->placeholder : s->name, true);
        d->setFocusEdit(1026);
        e->onChanged = [s]() {
            if (s->inNameChange)
                return;
            EditBox *box = s->dlg->edit(1026);
            QString text = box->text();
            // The first key replaces the placeholder (it was inserted in front of it). The callback
            // must not be replaced from inside itself, so a guard flag stops the re-entrant call.
            if (text.size() > s->placeholder.size() && text.endsWith(s->placeholder)) {
                text.chop(s->placeholder.size());
                s->inNameChange = true;
                box->setText(text);
                s->inNameChange = false;
            }
            s->name = text;
            // NEXT follows the text; USE DEFAULTS, once enabled, stays enabled.
            const bool ok = pageComplete(*s);
            s->dlg->setButtonEnabled(1317, ok);
            if (ok)
                s->dlg->setButtonEnabled(1316, true);
        };
        hint(41320);
        break;
    }
    case 2:
        choice(63512, 41326, {63513, 63514, 63515}, &s->age, 0);
        break;
    case 3:
        choice(63521, 41325, {63522, 63523}, &s->keyboard, 0);
        break;
    case 4:
        choice(63525, 41323, {63526, 63527}, &s->mode, 0);
        break;
    case 5: {
        const int mode = s->mode < 0 ? 0 : s->mode;
        const int age = s->age < 0 ? 2 : s->age;
        d->addText(pageRect(219, 47, 207, 114), shell.str(mode == 1 ? 63529 : 63528), large, Qt::black,
                   Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap);
        EditBox *e = d->addEdit(1026, pageRect(294, 176, 65, 28));
        e->setFont(large);
        e->setCentered(true);
        e->setMaxLength(4);
        e->setValidator([](QChar c) { return c.isDigit(); });
        if (s->goal <= 0)
            s->goal = minGoal(age, mode);
        e->setText(QString::number(s->goal));
        d->setFocusEdit(1026);
        e->onChanged = [s]() {
            s->goal = s->dlg->edit(1026)->text().toInt();
            s->dlg->setButtonEnabled(1317, s->goal > 0);
            s->dlg->setButtonEnabled(9302, s->goal > 0);
        };
        hint((mode == 1 ? 41332 : 41329) + age);
        break;
    }
    case 6:
        hint(41328);
        break;
    }

    // Frame buttons (window coordinates, y = 410).
    d->addButton(1316, QPoint(53, 410));
    d->addButton(1029, QPoint(241, 410));
    d->addButton(page == 6 ? 9302 : 1317, QPoint(374, 410));
    d->setButtonEnabled(1029, page > 0);
    d->setButtonEnabled(1316, page >= 2 && page <= 5 ? true : (page == 1 && pageComplete(*s)));
    if (page == 0 || page == 6)
        d->setButtonEnabled(1316, false);
    d->setButtonEnabled(page == 6 ? 9302 : 1317, pageComplete(*s));

    // Voice on entering each page.
    if (shell.prefs().voice) {
        static const int voices[7][3] = {{3723, 3724, 0}, {3725, 3726, 0}, {3727, 3728, 0}, {3729, 3730, 0},
                                         {3731, 3732, 0}, {0, 0, 0},       {3736, 3737, 3744}};
        Rand &rng = shell.session()->rng();
        if (page == 5) {
            shell.playVoiceId(s->mode == 1 ? (rng.range(0, 1) ? 3734 : 3735) : (rng.range(0, 1) ? 3733 : 3734));
        } else {
            const int count = voices[page][2] ? 3 : 2;
            shell.playVoiceId(voices[page][rng.range(0, count - 1)]);
        }
    }
}

} // namespace

void runRegistration(Shell &shell, std::function<void(bool)> done)
{
    auto s = std::make_shared<State>();
    s->shell = &shell;
    s->done = std::move(done);
    s->placeholder = shell.str(41319);

    auto *d = new GraphicDialog(shell, boardFor(0));
    s->dlg = d;
    d->setCloseOnButton(false);
    d->setCancelResult(0);
    d->beginPage();
    d->setOnButton([s](int id) {
        switch (id) {
        case 1316:
            useDefaults(s);
            break;
        case 1029:
            if (s->page > 0) {
                --s->page;
                showPage(s);
            }
            break;
        case 1317:
            if (pageComplete(*s) && leavePage(s)) {
                ++s->page;
                showPage(s);
            }
            break;
        case 9302:
            finish(s);
            break;
        case 1326:
        case 1327:
        case 1328: {
            const int index = id - 1326;
            int *value = s->page == 2 ? &s->age : s->page == 3 ? &s->keyboard : &s->mode;
            *value = index;
            for (int r : {1326, 1327, 1328})
                s->dlg->setChecked(r, r == id);
            s->dlg->setButtonEnabled(1317, true);
            if (s->page >= 2)
                s->dlg->setButtonEnabled(1316, true);
            break;
        }
        default:
            break;
        }
    });
    d->setOnKey([s](QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape)
            return true; // the wizard has no Cancel
        if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && pageComplete(*s)) {
            if (s->page == 6)
                finish(s);
            else if (leavePage(s)) {
                ++s->page;
                showPage(s);
            }
            return true;
        }
        return false;
    });
    d->open();
    showPage(s);
}

} // namespace qe
