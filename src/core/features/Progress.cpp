// SPDX-License-Identifier: GPL-3.0-or-later
// The progress window (Summary, Key Proficiency, Progress Over Time) and the
// certificates (spec 05 §7).
#include "features/Progress.h"

#include "lessons/CFormat.h"
#include "lessons/KeyAnalysis.h"
#include "lessons/Scoring.h"
#include "lessons/TextGen.h"
#include "session/Session.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"

#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>

#include <cmath>
#include <memory>

namespace qe {

namespace {

const QPoint kPage(10, 35);
enum Tab { Summary = 0, KeyProf = 1, OverTime = 2 };

// ------------------------------------------------------------------ chart
struct SlotBars {
    double value[3] = {0, 0, 0}; // front, middle, back
    QColor colour[3];
    QString label;
};

int niceStep(double max, bool five = true)
{
    // Observed on the original: data 40 -> step 6, 87 -> 20, 150 -> 30, 191 -> 30, i.e. the smallest
    // step of 1/2/3/6 x 10^n that gives at most 7 intervals up to the data maximum.
    // (data 31 -> 5, 40 -> 6, 60 -> 10, 87 -> 20, 150 -> 30, 191 -> 30)
    // Summary uses {1,2,3,5,6} x 10^n (31 -> 5), Over Time {1,2,3,6} x 10^n (31 -> 6): the two charts differ.
    static const int mantFive[] = {1, 2, 3, 5, 6};
    static const int mantNoFive[] = {1, 2, 3, 6};
    const int *mant = five ? mantFive : mantNoFive;
    const int count = five ? 5 : 4;
    for (int scale = 1; scale <= 100000; scale *= 10)
        for (int mi = 0; mi < count; ++mi)
            if (max / (mant[mi] * scale) <= 7.0)
                return mant[mi] * scale;
    return 100000;
}

// A vertical bar chart on a white plot area: grey Y axis with ticks and labels, grey baseline,
// the three bars of a slot overlapped (spec 05 §7.3).
QImage drawChart(const QSize &size, int axisX, int top, int base, const QVector<SlotBars> &barGroups, double pitch, double barWidth, double firstCentre,
                 bool framed = false)
{
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent); // the chart sits on the board's white panel, there is no plot box of its own
    QPainter p(&img);
    double max = 1;
    for (const SlotBars &s : barGroups)
        for (double v : s.value)
            max = qMax(max, v);
    const int step = niceStep(max, !framed);
    const int tickMax = int(max / step) * step; // the top label may lie below the data maximum
    const double scale = double(base - top) / max; // the largest value reaches the top of the plot
    const QColor grey(166, 166, 166);
    p.setPen(grey);
    if (framed) {
        // Progress Over Time: axis line, baseline and one 4 px tick under every slot; the Summary
        // chart has only the Y ticks (round-6 PG-S2 / PG-O2).
        p.drawLine(axisX + 1, top - 1, axisX + 1, base);
        p.drawLine(axisX + 1, base, size.width() - 10, base);
        for (int i = 0; i < qMax(5, int(barGroups.size())); ++i) {
            const int x = int(firstCentre + i * pitch + 0.5);
            p.drawLine(x, base + 1, x, base + 4);
        }
    }
    QFont f = Fonts::font(Fonts::Arial);
    f.setPixelSize(11);
    f.setStyleStrategy(QFont::NoAntialias); // solid digits like the original's
    p.setFont(f);
    for (int v = 0; v <= tickMax; v += step) { // the framed chart has no zero tick (the baseline is the zero) but a 0 label
        const int y = base - int(v * scale);
        p.setPen(grey);
        if (!(framed && v == 0))
            p.drawLine(axisX - 3, y, axisX, y);
        p.setPen(Qt::black);
        p.drawText(QRect(0, y - 6, axisX - (framed ? 5 : 6), 12), Qt::AlignRight | Qt::AlignVCenter, QString::number(v));
    }
    for (int i = 0; i < barGroups.size(); ++i) {
        const double cx = firstCentre + i * pitch;
        for (int k = 2; k >= 0; --k) { // back first
            const double v = barGroups[i].value[k];
            if (v <= 0)
                continue;
            const int h = qMax(1, int(v * scale));
            p.fillRect(QRectF(cx - barWidth / 2, base - h, barWidth, h), barGroups[i].colour[k]);
        }
        if (!barGroups[i].label.isEmpty()) {
            p.setPen(Qt::black);
            p.drawText(QRectF(cx - pitch / 2 + (framed ? 2 : 0), base + 6, pitch, 14), Qt::AlignHCenter | Qt::AlignTop, barGroups[i].label);
        }
    }
    p.end();
    return img;
}

// ------------------------------------------------------------------ state
struct State {
    Shell *shell = nullptr;
    GraphicDialog *dlg = nullptr;
    int tab = Summary;
    bool upper = false;
    bool zoom = false;
    int helpText = -1;
    int defaultHelp = 0;
    struct Hot {
        QRect rect; // stage coordinates
        QString text;
    };
    std::vector<Hot> hots;
    QString defaultText;
};

Session &sess(State &s) { return *s.shell->session(); }

QString statusText(State &s, const ModeStats &ms, int mode, int goal, int level)
{
    Shell &sh = *s.shell;
    const QString name = sess(s).user().user.firstName;
    const quint32 keys = ms.recentSum.keystrokes;
    const quint32 speed = typingSpeed(mode, keys, ms.recentSum.elapsedMs);
    const double frac = accuracyFraction(keys, ms.recentSum.errors);
    const int accuracy = accuracyPercent(keys, ms.recentSum.errors);
    const int adjusted = int(adjustedSpeed(speed, frac));
    if (goal <= adjusted && level == 2)
        return formatC(sh.str(mode == 1 ? 41280 : 41279), {name, goal});
    if (ms.recent.isEmpty() || keys == 0)
        return name + formatC(sh.str(74) + sh.str(mode == 1 ? 72 : 73), {goal});
    const quint32 t = ms.totalTypingMs < 30000 ? 1 : ms.totalTypingMs / 30000;
    const int hours = int(t / 60), minutes = int(t % 60);
    const int percent = goal > 0 ? int(double(adjusted) / double(goal) * 100.0) : 0;
    return name
        + formatC(sh.str(mode == 1 ? 69 : 68) + sh.str(mode == 1 ? 71 : 70), {int(speed), accuracy, adjusted, hours, minutes, percent, goal});
}

void addHot(State &s, const QRect &pageRect, const QString &text)
{
    s.hots.push_back({pageRect.translated(kPage + s.dlg->origin()), text});
}

void setHelp(State &s, const QString &text)
{
    if (s.helpText >= 0)
        s.dlg->setText(s.helpText, text);
}

// ------------------------------------------------------------------ tabs
void buildSummary(State &s)
{
    Shell &sh = *s.shell;
    GraphicDialog *d = s.dlg;
    Session &se = sess(s);
    const int mode = se.mode();
    const ModeStats &ms = se.user().stats.mode[size_t(mode)];
    const int goal = se.user().user.mode[size_t(mode)].userGoal;
    const int level = se.user().user.mode[size_t(mode)].level;
    const quint32 keys = ms.recentSum.keystrokes;
    const quint32 speed = typingSpeed(mode, keys, ms.recentSum.elapsedMs);
    const int adjusted = int(adjustedSpeed(speed, accuracyFraction(keys, ms.recentSum.errors)));

    const QFont dialogFont = Fonts::font(Fonts::Dialog);
    d->addText(QRect(QPoint(252, 58) + kPage, QSize(228, 132)), statusText(s, ms, mode, goal, level), dialogFont, Qt::black,
               Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
    s.defaultText = sh.str(7549);
    s.helpText = d->addText(QRect(QPoint(40, 275) + kPage, QSize(450, 30)), s.defaultText, Fonts::font(Fonts::Dialog), Qt::black,
                            Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);

    // The chart: AWPM (front), WPM, goal (back).
    SlotBars bars;
    bars.value[0] = adjusted;
    bars.value[1] = speed;
    bars.value[2] = goal;
    bars.colour[0] = QColor(0, 119, 160);
    bars.colour[1] = QColor(160, 200, 176);
    bars.colour[2] = QColor(144, 199, 207);
    const QSize size(120, 140);
    // Measured on the original: base at chart y 105, the top of the plot at 10, one 45 px bar.
    const QImage chart = drawChart(size, 28, 10, 106, {bars}, 60, 45, 59.5);
    const QPoint at(40, 84);
    d->addImage(chart, at + kPage - QPoint(0, 0));
    const QString unitAdj = mode == 1 ? QStringLiteral("AKPM") : QStringLiteral("AWPM");
    const QString unit = mode == 1 ? QStringLiteral("KPM") : QStringLiteral("WPM");
    addHot(s, QRect(at + QPoint(28, 0), QSize(92, 140)),
           QStringLiteral("Your %1 is currently %2. Your %3 is %4. Your goal speed is %5.").arg(unitAdj).arg(adjusted).arg(unit).arg(speed).arg(goal));
}

void buildOverTime(State &s)
{
    Shell &sh = *s.shell;
    GraphicDialog *d = s.dlg;
    Session &se = sess(s);
    const int mode = se.mode();
    const QList<HistoryRecord> &all = se.user().stats.mode[size_t(mode)].history;
    QList<HistoryRecord> recs = all;
    if (s.zoom && recs.size() > 10)
        recs = recs.mid(recs.size() - 10);
    const int first = int(all.size() - recs.size());

    const int n = qMax(4, int(recs.size()));
    QVector<SlotBars> barGroups(n);
    static const QColor colours[3][3] = {
        {QColor(0, 119, 160), QColor(160, 200, 176), QColor(144, 199, 207)},   // quiz
        {QColor(206, 115, 49), QColor(239, 148, 68), QColor(239, 198, 140)},   // speed test
        {QColor(222, 74, 66), QColor(255, 107, 99), QColor(255, 198, 198)},    // remedial
    };
    const QString unitAdj = mode == 1 ? QStringLiteral("AKPM") : QStringLiteral("AWPM");
    const QString unit = mode == 1 ? QStringLiteral("KPM") : QStringLiteral("WPM");
    const QSize size(357, 136);
    const int axisX = 34;
    const double pitch = qMin(62.0, 312.0 / n);
    const double barW = qMin(52.0, pitch - 6);
    const double firstCentre = 35.5 + pitch / 2;
    const QPoint at(90, 60);
    for (int i = 0; i < recs.size(); ++i) {
        const HistoryRecord &r = recs[i];
        const int g = r.kind == 2 ? 1 : r.kind == 1 ? 2 : 0;
        const quint32 speed = typingSpeed(mode, r.result.keystrokes, r.result.elapsedMs);
        const int adj = int(adjustedSpeed(speed, accuracyFraction(r.result.keystrokes, r.result.errors)));
        SlotBars &b = barGroups[i];
        b.value[0] = adj;
        b.value[1] = speed;
        b.value[2] = r.goalAtTime;
        for (int k = 0; k < 3; ++k)
            b.colour[k] = colours[g][k];
        b.label = QString::number(first + i + 1);

        QString label;
        switch (r.kind) {
        case 1: label = QStringLiteral("Repeat: ") + r.title + QLatin1Char('\n') + r.keys; break;
        case 2: label = QStringLiteral("Speed Test:"); break;
        case 3: label = r.title + QLatin1Char('\n') + (r.keys.contains(QStringLiteral("MPIOKNHUJLY")) ? QStringLiteral("MPIOKNHUJLY") : r.keys); break;
        case 4: label = r.title + QLatin1Char('\n'); break;
        case 5: label = QStringLiteral("Advanced Quiz:"); break;
        default: label = QStringLiteral("Other:"); break;
        }
        const QString date = QLocale::c().toString(QDateTime::fromSecsSinceEpoch(r.time).date(), QStringLiteral("MMM dd, yyyy"));
        const QString text = label + QLatin1Char('\n') + date + QStringLiteral("\nGoal :%1\n%2:%3\n%4:%5")
                                                                    .arg(r.goalAtTime).arg(unit).arg(speed).arg(unitAdj).arg(adj);
        const QPointF c(firstCentre + i * pitch, 0);
        addHot(s, QRect(at + QPoint(int(c.x() - pitch / 2), 0), QSize(int(pitch), size.height())), text);
    }
    const QImage chart = drawChart(size, axisX, 10, 107, barGroups, pitch, barW, firstCentre, true);
    d->addImage(chart, at + kPage);

    d->addButton(2206, QPoint(359, 214) + kPage);
    d->setButtonEnabled(2206, all.size() > 10); // zooming only makes sense with more than 10 records
    s.defaultText = sh.str(7551);
    s.helpText = d->addText(QRect(QPoint(40, 285) + kPage, QSize(450, 46)), s.defaultText, Fonts::font(Fonts::Dialog), Qt::black,
                            Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
}

void buildKeyProf(State &s)
{
    Shell &sh = *s.shell;
    GraphicDialog *d = s.dlg;
    Session &se = sess(s);
    const int mode = se.mode();
    const bool ten = mode == 1;
    const QVector<quint16> block = se.keyStats(mode).displayed();
    const QString known = TextGenerator::knownKeys(mode, se.user().user.mode[size_t(mode)].knownKeys);

    QImage img(QSize(523, 431), QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    auto draw = [&](int mavisOrCtrl, bool mavis, const QPoint &pos) -> QSize {
        const Bitmap bm = mavis ? sh.assets().mavis(mavisOrCtrl) : sh.assets().anyBitmap(mavisOrCtrl);
        if (bm.isNull())
            return QSize();
        const SpritePtr sp = makeBitmapSprite(bm, sh.stage().palette());
        p.drawImage(pos, sp->image);
        return sp->image.size();
    };
    draw(ten ? 3178 : 3179, true, QPoint(1, 44) + kPage);
    {
        // The legend strip is copied with its columns 15 .. width - 16 only (spec 05 §7.5).
        const Bitmap bm = sh.assets().anyBitmap(1323);
        if (!bm.isNull()) {
            const SpritePtr sp = makeBitmapSprite(bm, sh.stage().palette());
            const int w = sp->image.width();
            p.drawImage(QPoint(25, 195) + kPage, sp->image, QRect(15, 0, qMax(0, w - 31), sp->image.height()));
        }
    }

    QFont keycap = Fonts::font(Fonts::ArialBold);
    keycap.setPixelSize(18);
    p.setFont(keycap);

    auto marker = [&](QChar c, const QPoint &pos, bool wide) {
        const int acc = keyAccuracy(block, c, mode);
        const bool isKnown = isKnownChar(c, known);
        const QPoint at = pos + kPage;
        QString tip;
        if (isKnown) {
            const int base = acc < 70 ? 400 : acc < 85 ? 401 : 402;
            draw(wide ? base + 3 : base, false, at);
            tip = acc == 0 ? sh.str(ten ? 63560 : 63545) : QStringLiteral("%1: %2%").arg(c).arg(acc);
        }
        p.setPen(Qt::black);
        if (c != QLatin1Char('`') && c != QLatin1Char('\\')) // these two keycaps stay blank on the original
            p.drawText(QRect(at, QSize(wide ? 64 : 31, 25)), Qt::AlignCenter, QString(c));
        if (isKnown)
            addHot(s, QRect(pos, QSize(33, 33)), tip);
    };
    if (ten) {
        static const char *rows[3] = {"789", "456", "123"};
        static const int ys[3] = {83, 111, 140};
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                marker(QChar(rows[r][i]), QPoint(33 * i + 200, ys[r]), false);
        marker(QLatin1Char('0'), QPoint(200, 167), true);
        marker(QLatin1Char('.'), QPoint(66 + 200, 167), false);
    } else {
        static const int lower[4] = {41237, 41239, 41241, 41243};
        static const int upper[4] = {41236, 41238, 41240, 41242};
        for (int r = 0; r < 4; ++r) {
            const QString row = sh.str(s.upper ? upper[r] : lower[r]);
            for (int i = 0; i < row.size(); ++i) {
                static const int x0[4] = {11, 59, 71, 82};
                static const int y0[4] = {54, 82, 110, 138};
                marker(row[i], QPoint(33 * i + x0[r], y0[r]), false);
            }
        }
    }
    p.end();
    d->addImage(img, QPoint(0, 0));
    if (!ten) {
        // The SHIFT buttons lie over the keyboard picture, so they are added after it.
        d->addButton(1324, QPoint(10, 139) + kPage);
        d->addButton(1325, QPoint(425, 139) + kPage);
    }

    s.defaultText = sh.str(ten ? 7560 : 7550);
    s.helpText = d->addText(QRect(QPoint(40, 285) + kPage, QSize(450, 40)), s.defaultText, Fonts::font(Fonts::Dialog), Qt::black,
                            Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
}

void showTab(const std::shared_ptr<State> &sp)
{
    State &s = *sp;
    GraphicDialog *d = s.dlg;
    Shell &sh = *s.shell;
    Session &se = sess(s);
    const int mode = se.mode();
    d->clearPage();
    s.hots.clear();
    s.helpText = -1;
    static const int boardsTyping[3] = {3172, 3174, 3170};
    static const int boardsTen[3] = {3173, 3174, 3171};
    d->setBoard((mode == 1 ? boardsTen : boardsTyping)[s.tab]);

    d->addTab(1321, QPoint(33, 4));
    d->addTab(1320, QPoint(195, 4));
    d->addTab(1322, QPoint(357, 4));
    d->setChecked(1321, s.tab == Summary);
    d->setChecked(1320, s.tab == KeyProf);
    d->setChecked(1322, s.tab == OverTime);

    switch (s.tab) {
    case Summary: buildSummary(s); break;
    case KeyProf: buildKeyProf(s); break;
    case OverTime: buildOverTime(s); break;
    }
    // Bottom row.
    if (s.tab == Summary) {
        const ModeStats &ms = se.user().stats.mode[size_t(mode)];
        const quint32 speed = typingSpeed(mode, ms.recentSum.keystrokes, ms.recentSum.elapsedMs);
        const int adjusted = int(adjustedSpeed(speed, accuracyFraction(ms.recentSum.keystrokes, ms.recentSum.errors)));
        const bool achieved = se.user().user.mode[size_t(mode)].level == 2 && adjusted >= se.user().user.mode[size_t(mode)].userGoal;
        d->addButton(2201, QPoint(20, 383));
        d->addButton(achieved ? 7514 : 2203, QPoint(187, 383));
        d->addButton(2202, QPoint(422, 383));
    } else {
        d->addButton(2201, QPoint(72, 396));
        d->addButton(2202, QPoint(358, 396));
    }
    d->clearFocus(); // no button is focused at entry (round-7 PG-S4, left SHIFT)
    (void)sh;
}

// The tab as an image: what the dialog shows.
bool printTab(State &s)
{
    Shell &sh = *s.shell;
    static const char *names[3] = {"Progress Summary Graph", "Key Proficiency Graph", "Progress Over Time Graph"};
    const QString path = sh.chooseFile(QString::fromLatin1(names[s.tab]), QStringLiteral("*.pdf"), true, QStringLiteral("Progress.pdf"));
    if (path.isEmpty())
        return false;
    const QImage full = sh.stage().render();
    const QImage shot = full.copy(QRect(s.dlg->origin(), s.dlg->boardSize()));
    QPdfWriter pdf(path);
    pdf.setPageSize(QPageSize(QPageSize::Letter));
    pdf.setTitle(QString::fromLatin1(names[s.tab]));
    QPainter p(&pdf);
    const QRect page = p.viewport();
    const QSize target = shot.size().scaled(page.size(), Qt::KeepAspectRatio);
    p.drawImage(QRect(QPoint(0, 0), target), shot);
    return p.end();
}

} // namespace

void openProgress(Shell &shell, int firstTab)
{
    if (!shell.session() || !shell.session()->loggedIn())
        return;
    auto s = std::make_shared<State>();
    s->shell = &shell;
    s->tab = qBound(0, firstTab, 2);
    const int mode = shell.session()->mode();
    auto *d = new GraphicDialog(shell, mode == 1 ? 3173 : 3172);
    s->dlg = d;
    d->setOrigin(QPoint(57, 22));
    d->setCloseOnButton(false);
    d->setCancelResult(0);
    d->beginPage();

    d->setOnButton([s](int id) {
        State &st = *s;
        switch (id) {
        case 1321: case 1320: case 1322: {
            const int tab = id == 1321 ? Summary : id == 1320 ? KeyProf : OverTime;
            if (tab != st.tab) {
                st.tab = tab;
                showTab(s);
            }
            break;
        }
        case 1324: case 1325:
            st.upper = !st.upper;
            showTab(s);
            break;
        case 2206:
            st.zoom = !st.zoom;
            showTab(s);
            break;
        case 2201:
            printTab(st);
            break;
        case 2203:
            printCertificate(*st.shell, false);
            break;
        case 7514:
            printCertificate(*st.shell, true);
            break;
        case 2202:
            st.dlg->close(0);
            break;
        default:
            break;
        }
    });
    d->moveHook = [s](const QPoint &p) {
        State &st = *s;
        QString text = st.defaultText;
        for (const State::Hot &h : st.hots)
            if (h.rect.contains(p))
                text = h.text;
        setHelp(st, text);
        return false;
    };
    d->setOnKey([s](QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape) {
            s->dlg->close(0);
            return true;
        }
        return false;
    });
    showTab(s);
    d->open();
    if (shell.prefs().voice)
        shell.playVoiceOnce(QStringLiteral("ProgressIntro"), shell.session()->rng().range(0, 1) ? 3721 : 3722);
}

void registerProgressActions(Shell &shell)
{
    shell.registerAction(QStringLiteral("Progress"), [](Shell &s) { openProgress(s, Summary); });
    shell.registerAction(QStringLiteral("Summary"), [](Shell &s) { openProgress(s, Summary); });
    shell.registerAction(QStringLiteral("KeyProf"), [](Shell &s) { openProgress(s, KeyProf); });
    shell.registerAction(QStringLiteral("OverTime"), [](Shell &s) { openProgress(s, OverTime); });
}

// ------------------------------------------------------------------ certificates
bool printCertificate(Shell &shell, bool completion, int accuracyOverride, int adjustedOverride)
{
    Session *se = shell.session();
    if (!se)
        return false;
    const Bitmap bm = shell.assets().mavis(completion ? 506 : 502);
    QImage img;
    if (!bm.isNull())
        img = bm.image.convertToFormat(QImage::Format_ARGB32);
    else
        img = QImage(QSize(2400, 3150), QImage::Format_ARGB32);
    if (bm.isNull())
        img.fill(Qt::white);
    const int mode = se->mode();
    const ModeStats &ms = se->user().stats.mode[size_t(mode)];
    const QString name = se->user().user.firstName + (se->user().user.lastName.isEmpty() ? QString() : QLatin1Char(' ') + se->user().user.lastName);
    const QDate today = QDate::currentDate();
    QPainter p(&img);
    QFont f = Fonts::font(Fonts::Dialog);
    f.setPixelSize(67); // 16 pt at 300 dpi
    p.setFont(f);
    p.setPen(Qt::black);
    const QLocale c = QLocale::c();
    if (!completion) {
        const quint32 keys = ms.recentSum.keystrokes;
        const double frac = accuracyFraction(keys, ms.recentSum.errors);
        const int acc = accuracyOverride >= 0 ? accuracyOverride : accuracyPercent(keys, ms.recentSum.errors);
        const int adj = adjustedOverride >= 0 ? adjustedOverride : int(adjustedSpeed(typingSpeed(mode, keys, ms.recentSum.elapsedMs), frac));
        p.drawText(QRect(QPoint(998, 1015), QPoint(1718, 1073)), Qt::AlignHCenter | Qt::AlignVCenter, name);
        p.drawText(QRect(QPoint(704, 1945), QPoint(913, 2002)), Qt::AlignLeft | Qt::AlignTop, QStringLiteral("%1%").arg(acc));
        p.drawText(QRect(QPoint(704, 2148), QPoint(913, 2206)), Qt::AlignLeft | Qt::AlignTop, QString::number(adj));
        p.drawText(QPoint(1362, 1945 + 60), c.toString(today, QStringLiteral("MMMM d, yyyy")));
    } else {
        const int goal = se->user().user.mode[size_t(mode)].userGoal;
        const quint32 t = ms.totalTypingMs;
        QString hours;
        if (t == 0)
            hours = QStringLiteral("0");
        else if (t <= 16200000u)
            hours = QString::number(double(t) / 1800000.0, 'f', 2);
        else
            hours = QString::number(t / 1800000u);
        p.drawText(QRect(QPoint(425, 1593), QPoint(1473, 1651)), Qt::AlignHCenter | Qt::AlignVCenter, name);
        p.drawText(QPoint(1367, 1758 + 60), QString::number(goal));
        p.drawText(QPoint(1103, 1899 + 60), hours);
        p.drawText(QPoint(790, 2051 + 60), QString::number(today.day()));
        p.drawText(QPoint(1178, 2051 + 60), c.toString(today, QStringLiteral("MMMM")) + QLatin1Char(','));
        p.drawText(QPoint(1426, 2051 + 60), QString::number(today.year()));
    }
    p.end();

    const QString path = shell.chooseFile(QStringLiteral("MAVIS CERTIFICATE"), QStringLiteral("*.pdf"), true, QStringLiteral("Certificate.pdf"));
    if (path.isEmpty())
        return false;
    QPdfWriter pdf(path);
    pdf.setPageSize(QPageSize(QPageSize::Letter));
    pdf.setTitle(QStringLiteral("MAVIS CERTIFICATE"));
    QPainter pp(&pdf);
    const QRect page = pp.viewport();
    const QSize target = img.size().scaled(page.size(), Qt::KeepAspectRatio);
    pp.drawImage(QRect(QPoint(0, 0), target), img);
    return pp.end();
}

} // namespace qe
