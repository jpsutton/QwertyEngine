// SPDX-License-Identifier: GPL-3.0-or-later
// The ergonomics checklist and evaluation (spec 05 §8).
#include "features/Ergonomics.h"

#include "session/Session.h"
#include "shell/AviPlayer.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QPainter>
#include <QSet>

#include <memory>

namespace qe {

namespace {

const QPoint kPageOrigin(322, 35); // page board 12587 (318x404) on the right-hand part of the window
enum Page { Checklist = 0, Evaluation = 1 };

// Pictures P[i][k] of the question pictures (spec 05 §8).
const int kPictures[13][3] = {
    {0, 0, 0},
    {11544, 11543, 11545}, {11546, 11547, 11548}, {11550, 11549, 11551}, {11552, 11553, 11554},
    {11556, 11557, 11555}, {11559, 11558, 11560}, {11562, 11563, 11561}, {11564, 11565, 11566},
    {11568, 11569, 11567}, {11571, 11570, 11572}, {11573, 11574, 11575}, {11577, 11578, 11576},
};

// Bob's parts: current, good, bad and position (spec 05 §8).
struct Part {
    int current, good, bad, x, y;
};
const Part kParts[13] = {
    {0, 0, 0, 0, 0},
    {11520, 11519, 11521, 44, 328}, {11526, 11525, 11527, 85, 209}, {11541, 11540, 11542, 114, 165},
    {11529, 11528, 11530, 97, 146}, {11514, 11513, 11515, 182, 121}, {11508, 11507, 11509, 158, 289},
    {11532, 11531, 11533, 206, 45}, {11511, 11510, 11512, 226, 267}, {11517, 11516, 11518, 26, 67},
    {11535, 11534, 11536, 42, 47},  {11538, 11537, 11539, 0, 156},   {11523, 11522, 11524, 55, 167},
};

const char *kChecklistVoices[14] = {"ergobob", "ergfoot", "ergleg", "ergwrist", "ergmouse", "ergchair", "ergnlegs",
                                    "ergbody", "ergheight", "ergtext", "ergscreen", "ergtable", "ergkeybrd", "ergocong"};

int videoFor(int i)
{
    switch (i) {
    case 3: return 5;
    case 5: case 6: case 8: return 4;
    case 9: case 10: return 7;
    case 11: case 12: return 8;
    default: return 0;
    }
}

struct State {
    Shell *shell = nullptr;
    GraphicDialog *dlg = nullptr;
    int page = Checklist;
    int forceFocus = 12530; // the Checklist tab has the focus at open; a tab switch moves it to the new tab
    int i = 0;
    int rating[14];
    int flip[14];
    QSet<int> spoken[2];
    std::unique_ptr<AviPlayer> video;
};

// Pieces of art are keyed on palette index 0 (magenta); only the opaque page board is not.
QImage ctrlImage(Shell &sh, int id)
{
    const Bitmap bm = sh.assets().anyBitmap(id);
    return bm.isNull() ? QImage() : makeBitmapSprite(bm, sh.stage().palette(), true, 0)->image;
}

QImage mavisImage(Shell &sh, int id, bool opaque = false)
{
    const Bitmap bm = sh.assets().mavis(id);
    return bm.isNull() ? QImage() : makeBitmapSprite(bm, sh.stage().palette(), !opaque, opaque ? -1 : 0)->image;
}

void showPage(const std::shared_ptr<State> &sp)
{
    State &s = *sp;
    Shell &sh = *s.shell;
    GraphicDialog *d = s.dlg;
    const int previouslyFocused = d->focusedButton(); // a clicked NEXT keeps the focus on the next page
    d->clearPage();
    const ErgoInfo &ergo = sh.session()->user().ergo;

    // Bob: the board's left side with the parts coloured by the answers.
    {
        QImage bob(QSize(320, 390), QImage::Format_ARGB32_Premultiplied);
        bob.fill(Qt::transparent);
        QPainter p(&bob);
        for (int q = 1; q <= 12; ++q) {
            const Part &pt = kParts[q];
            const QPoint at(pt.x, pt.y - 20);
            if (q == s.i)
                p.drawImage(at, mavisImage(sh, pt.current));
            if (s.rating[q] == 0)
                p.drawImage(at, mavisImage(sh, pt.good));
            else if (s.rating[q] == 1 || s.rating[q] == 2)
                p.drawImage(at, mavisImage(sh, pt.bad));
        }
        p.end();
        d->addImage(bob, QPoint(0, 0));
    }
    d->addImage(mavisImage(sh, 12587, true).copy(0, 0, 368, 357), kPageOrigin); // clipped to the page

    const QFont font = Fonts::font(Fonts::Dialog);
    const int i = s.i;
    const bool checklist = s.page == Checklist;
    // Title strip.
    const int strip = checklist ? 12539 + i : (i == 0 ? 12539 : i == 13 ? 12552 : 12538);
    d->addImage(ctrlImage(sh, strip), kPageOrigin + QPoint(28, 26));
    if (i == 0 || i == 13) {
        const int panel = checklist ? (i == 0 ? 12534 : 12535) : (i == 0 ? 12536 : 12537);
        d->addImage(ctrlImage(sh, panel), kPageOrigin + QPoint(25, 82));
    } else if (checklist) {
        d->addText(QRect(kPageOrigin + QPoint(30, 85), QSize(260, 55)), sh.str(63599 + i), font, Qt::black,
                   Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
        static const QPoint slotPos[3] = {QPoint(30, 140), QPoint(120, 140), QPoint(205, 140)};
        for (int k = 0; k < 3; ++k)
            d->addImage(mavisImage(sh, kPictures[i][k]), kPageOrigin + slotPos[k]);
        for (int k = 0; k < 3; ++k) {
            if (s.rating[i] != 3 && ergo.items[size_t(i)].slot[size_t(k)] == s.rating[i])
                d->addImage(mavisImage(sh, 12588), kPageOrigin + slotPos[k]);
        }
    } else {
        QString text;
        if (s.rating[i] == 3)
            text = sh.str(85);
        else
            text = sh.str(63614 + 3 * (i - 1) + (s.rating[i] == 0 ? 0 : s.flip[i]));
        d->addText(QRect(kPageOrigin + QPoint(30, 85), QSize(260, 120)), text, font, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
    }
    if (!checklist && i <= 13) {
        // The Video button is on every Evaluation page and enabled only for questions with a video.
        d->addButton(12553, kPageOrigin + QPoint(210, 224));
        d->setButtonEnabled(12553, videoFor(i) != 0);
    }
    // The instruction line depends only on the view, never on i (spec 05 §8).
    d->addText(QRect(kPageOrigin + QPoint(32, 285), QSize(255, 45)), sh.str(checklist ? 63612 : 63613), font, Qt::black,
                   Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);

    // Frame.
    d->addTab(12530, QPoint(427, 5));
    d->addTab(12531, QPoint(533, 5));
    d->setChecked(12530, checklist);
    d->setChecked(12531, !checklist);
    d->addButton(12554, QPoint(342, 403));
    d->addButton(12555, QPoint(438, 403));
    d->addButton(2202, QPoint(547, 403));
    d->setButtonEnabled(12554, !(checklist && i == 0));
    d->setButtonEnabled(12555, !(!checklist && i == 13));
    if (s.forceFocus) {
        d->setFocusButton(s.forceFocus);
        s.forceFocus = 0;
    } else if (previouslyFocused > 0) {
        d->setFocusButton(previouslyFocused); // a clicked BACK / NEXT keeps the focus (ER8)
    } else {
        d->clearFocus();
    }

    // Narration: each item at most once per opening and page.
    if (sh.prefs().voice && !s.spoken[s.page].contains(i)) {
        if (checklist) {
            s.spoken[s.page].insert(i);
            sh.playVoice(QString::fromLatin1(kChecklistVoices[i]));
        } else if (i == 0 || i == 13) {
            s.spoken[s.page].insert(i);
            sh.playVoice(i == 0 ? QStringLiteral("ergoeval") : QStringLiteral("ergoend"));
        }
    }
}

void setMenu(Shell &sh, bool enable)
{
    const ButtonOp op = enable ? ButtonOp::Enable : ButtonOp::Disable;
    for (const char *n : {"IDC_GOTO", "IDC_TO_PROGRESS", "IDC_SETTNGS", "IDHELP", "IDC_PAUSE", "IDC_EXIT", "IDC_SHUT_DOWN"})
        sh.setElement(QString::fromLatin1(n), op);
    if (enable) {
        sh.applyCommonFeatureState();
        sh.setElement(QStringLiteral("IDC_TO_PROGRESS"), ButtonOp::Enable);
        sh.setElement(QStringLiteral("IDHELP"), ButtonOp::Enable);
        sh.setElement(QStringLiteral("IDC_EXIT"), ButtonOp::Enable);
        sh.setElement(QStringLiteral("IDC_SHUT_DOWN"), ButtonOp::Enable);
    }
}

} // namespace

void openErgonomics(Shell &shell)
{
    if (!shell.session() || !shell.session()->loggedIn())
        return;
    auto s = std::make_shared<State>();
    s->shell = &shell;
    const ErgoInfo &ergo = shell.session()->user().ergo;
    for (int q = 0; q < 14; ++q) {
        s->rating[q] = ergo.items[size_t(q)].rating;
        s->flip[q] = shell.session()->rng().range(1, 2);
    }
    auto *d = new GraphicDialog(shell, 11506);
    s->dlg = d;
    d->setOrigin(QPoint(0, 20));
    d->setCloseOnButton(false);
    d->setCancelResult(0);
    d->beginPage();
    setMenu(shell, false);

    auto close = [s]() {
        Shell &sh = *s->shell;
        if (s->video)
            s->video->stop();
        ErgoInfo &e = sh.session()->user().ergo;
        for (int q = 0; q < 14; ++q)
            e.items[size_t(q)].rating = quint8(s->rating[q]);
        sh.session()->save();
        setMenu(sh, true);
        s->dlg->close(0);
    };
    d->setOnButton([s, close](int id) {
        State &st = *s;
        switch (id) {
        case 12530:
            if (st.page != Checklist) {
                st.page = Checklist;
                st.forceFocus = 12530;
                showPage(s);
            }
            break;
        case 12531:
            if (st.page != Evaluation) {
                st.page = Evaluation;
                st.forceFocus = 12531;
                showPage(s);
            }
            break;
        case 12555:
            if (st.page == Checklist && st.i == 13) {
                st.page = Evaluation;
                st.i = 0;
            } else if (st.i < 13) {
                ++st.i;
            }
            showPage(s);
            break;
        case 12554:
            if (st.page == Evaluation && st.i < 1) {
                st.page = Checklist;
                st.i = 13;
            } else if (st.i > 0) {
                --st.i;
            }
            showPage(s);
            break;
        case 12553: {
            // BODYnn.AVI for the question (spec 05 §8), shown over the board until it ends or a click.
            const int n = videoFor(st.i);
            if (!n || !AviPlayer::available())
                break;
            if (!st.video) {
                st.video = std::make_unique<AviPlayer>(st.shell->stage());
                st.video->setZ(1100);
                st.video->onFinished = [s](bool) { s->video->stop(); };
            }
            const QString path = st.shell->install().aviFile(QStringLiteral("BODY%1.AVI").arg(n, 2, 10, QLatin1Char('0')));
            if (!path.isEmpty())
                st.video->play(path, QPoint(160, 80));
            break;
        }
        case 2202:
            close();
            break;
        default:
            break;
        }
    });
    d->pressHook = [s](const QPoint &p, Qt::MouseButton b) {
        State &st = *s;
        if (st.video && st.video->playing()) {
            st.video->stop(); // a click ends the video
            return true;
        }
        if (b != Qt::LeftButton || st.page != Checklist || st.i < 1 || st.i > 12)
            return false;
        static const QRect hits[3] = {QRect(QPoint(30, 140), QPoint(115, 215)), QRect(QPoint(120, 140), QPoint(200, 215)),
                                      QRect(QPoint(205, 140), QPoint(290, 215))};
        for (int k = 0; k < 3; ++k) {
            if (hits[k].translated(kPageOrigin + st.dlg->origin()).contains(p)) {
                st.rating[st.i] = st.shell->session()->user().ergo.items[size_t(st.i)].slot[size_t(k)];
                showPage(s);
                return true;
            }
        }
        return false;
    };
    d->setOnKey([close](QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape) {
            close();
            return true;
        }
        return false;
    });
    showPage(s);
    d->open();
}

void registerErgonomicsAction(Shell &shell)
{
    shell.registerAction(QStringLiteral("Ergonomics"), [](Shell &s) { openErgonomics(s); });
}

} // namespace qe
