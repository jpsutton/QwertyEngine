// SPDX-License-Identifier: GPL-3.0-or-later
// The Custom Lesson wizard (spec 05 §6.6).
#include "features/CustomWizard.h"

#include "lessons/CFormat.h"
#include "lessons/ItemBuilder.h"
#include "lessons/TextGen.h"
#include "session/Session.h"
#include "shell/Controls.h"
#include "shell/Dialog.h"
#include "shell/Shell.h"
#include "shell/Text.h"
#include "users/CustomLessons.h"

#include <QPainter>
#include <QPolygon>
#include <QFile>
#include <QFileInfo>

#include <memory>

namespace qe {

namespace {

const QPoint kPage(10, 29);

struct Source {
    QString name;
    int code; // 0x1000 | code in the lesson; -1 = standard speed test content
};

struct W {
    Shell *shell = nullptr;
    GraphicDialog *dlg = nullptr;
    int page = 0;
    bool edit = false;
    QString editFile;
    LessonRecord base;
    QString title;
    int category = 0; // 0 standard, 1 dictation, 2 transcription, 3 speed test
    int sourceIndex = 0;
    std::vector<Source> sources;
    bool userText = false;
    QString userTextValue;
    int type = 3;
    int timeLimit = 0, maxErrors = 0, length = 0, speed = 0, accuracy = 90;
    bool limitsInit = false, goalsInit = false;
    std::unique_ptr<ListBox> list;
    int descText = -1, helpText = -1, sourceLabel = -1;
    int hoverHelp = 0; // the help string the pointer is on (page 1): leaving it blanks the panel
    std::function<void(const QString &)> done;
};

Session &sess(W &w) { return *w.shell->session(); }
int modeOf(W &w) { return sess(w).mode(); }

void fillSources(W &w)
{
    Shell &sh = *w.shell;
    w.sources.clear();
    const int mode = modeOf(w);
    if (w.category == 0) {
        if (mode == 1) {
            w.sources.push_back({sh.str(7160), 0x04});
        } else {
            static const int ids[10] = {7140, 7141, 7142, 7143, 7144, 7145, 7146, 7147, 7148, 7149};
            static const int codes[10] = {0x1F, 0x02, 0x00, 0x20, 0x03, 0x04, 0x05, 0x06, 0x07, 0x01};
            for (int i = 0; i < 10; ++i)
                w.sources.push_back({sh.str(ids[i]), codes[i]});
        }
    } else if (w.category == 1) {
        for (int k = 0; k < 10; ++k)
            w.sources.push_back({sh.str(7220 + k), 0x15 + k});
    } else if (w.category == 2) {
        for (int k = 0; k < 12; ++k)
            w.sources.push_back({sh.str(7200 + k), 0x09 + k});
    } else {
        w.sources.push_back({QStringLiteral("Standard Mavis Content"), -1});
    }
    w.sourceIndex = 0;
}

QString describeSource(W &w)
{
    Shell &sh = *w.shell;
    if (w.category == 3)
        return QString();
    if (w.category == 1)
        return sh.str(7484);
    if (w.category == 2)
        return sh.str(7483);
    if (modeOf(w) == 1)
        return sh.str(7482);
    return sh.str(7485 + qBound(0, w.sourceIndex, 11));
}

bool gameWithoutTimeLimit(int type) { return type == 4 || type == 5 || type == 8 || type == 12 || type == 13; }
bool fixedLength(const W &w) { return w.category == 1 || w.category == 2 || w.userText; }

void initLimits(W &w)
{
    if (w.limitsInit)
        return;
    w.limitsInit = true;
    const int mode = modeOf(w);
    const int level = sess(w).course().level();
    w.accuracy = sess(w).course().mu().accuracyGoal ? sess(w).course().mu().accuracyGoal : 90;
    if (w.edit) {
        w.timeLimit = w.base.timeLimit;
        w.maxErrors = w.base.maxErrors;
        w.length = mode == 1 ? w.base.text.size() : w.base.text.size() / 5;
        return;
    }
    // A user text sets the length and the error limit from its own size (round-7 D.1).
    const int chars = w.userText && !w.userTextValue.isEmpty() ? int(w.userTextValue.size()) : (level + 1) * 150;
    w.length = qMin(999, mode == 1 ? chars : chars / 5);
    w.maxErrors = qMin(255, chars / qMax(1, 100 - w.accuracy));
    w.timeLimit = 0;
}

void initGoals(W &w)
{
    if (w.goalsInit)
        return;
    w.goalsInit = true;
    const int mode = modeOf(w);
    const int level = sess(w).course().level();
    static const int typing[3] = {35, 45, 65};
    static const int ten[3] = {120, 180, 220};
    w.speed = (mode == 1 ? ten : typing)[qBound(0, level, 2)];
    if (w.edit) {
        w.speed = w.base.targetSpeed;
        w.accuracy = w.base.accuracyGoal;
    }
}

struct Spin {
    int editId;
    QRect rect; // page-relative
    int *value;
    int min, max;
};

void setHelp(W &w, int stringId)
{
    if (w.helpText >= 0)
        w.dlg->setText(w.helpText, stringId ? w.shell->str(stringId) : QString());
}

struct Pages {
    std::vector<Spin> spins;
    std::vector<std::pair<QRect, int>> hovers; // page-relative rectangles and help ids
};

void showPage(const std::shared_ptr<W> &sp, std::shared_ptr<Pages> pages);

QString generateText(W &w, LessonRecord &rec)
{
    Session &se = sess(w);
    const int mode = modeOf(w);
    if (w.userText)
        return w.userTextValue;
    const Source &src = w.sources[size_t(w.sourceIndex)];
    LessonItem item;
    item.rec.mode = quint16(mode);
    item.windowType = 3;
    item.setFlag(19, true);
    if (src.code < 0) {
        const int age = se.user().user.ageGroup;
        TextGenerator gen([&se](int id) { return se.lessonObject(id); }, se.rng());
        return TextGenerator::postProcess(gen.entries(age == 2 ? 9080 : age == 1 ? 9081 : 9082, 1), false, false).text;
    }
    item.textIsSource = true;
    item.source = TextGenerator::keywordForCode(src.code);
    item.length = mode == 1 ? w.length : w.length * 5;
    if (w.category == 1)
        item.setFlag(6, true);
    if (w.category == 2)
        item.setFlag(5, true);
    itembuilder::generateText(se, item);
    // Dictation: the cue map and the clip names.
    if (!item.cues.isEmpty()) {
        QString map(item.rec.text.size(), QLatin1Char(' '));
        QStringList clips;
        for (const DictationCue &c : std::as_const(item.cues)) {
            clips << c.name;
            const QString tag = QStringLiteral("d%1").arg(clips.size(), 2, 10, QLatin1Char('0'));
            for (int i = 0; i < tag.size() && c.position + i < map.size(); ++i)
                map[c.position + i] = tag[i];
        }
        rec.cueMap = map;
        rec.dictationClips = clips;
    }
    return item.rec.text;
}

void finishWizard(const std::shared_ptr<W> &sp)
{
    W &w = *sp;
    Shell &sh = *w.shell;
    Session &se = sess(w);
    const int mode = modeOf(w);
    LessonRecord rec = w.edit ? w.base : LessonRecord();
    rec.tag = "Mavis100";
    rec.trailer = 32;
    rec.title = w.title.isEmpty() ? sh.str(7507) : w.title;
    rec.timeLimit = quint16(w.timeLimit);
    rec.maxErrors = quint16(w.maxErrors);
    rec.targetSpeed = quint16(w.speed);
    rec.accuracyGoal = quint16(w.accuracy);
    rec.mode = quint16(mode);
    rec.lessonType = quint16(w.category == 3 ? 11 : (w.category != 0 ? 3 : w.type));
    rec.sourceId = w.userText ? 0x8000 : (w.sources[size_t(w.sourceIndex)].code < 0 ? 0x8000 : quint16(0x1000 | w.sources[size_t(w.sourceIndex)].code));
    rec.definitionFlags.fill(0);
    rec.definitionFlags[19] = 1;
    if (w.category == 1)
        rec.definitionFlags[6] = 1;
    if (w.category == 2)
        rec.definitionFlags[5] = 1;
    rec.cueMap.clear();
    rec.dictationClips.clear();
    rec.text = generateText(w, rec);

    LessonItem tmp;
    tmp.rec = rec;
    tmp.windowType = rec.lessonType;
    itembuilder::combineOptions(se, tmp, 0, 1, rec.lessonType >= 4 && rec.lessonType != 11 ? 1 : 0);
    rec.optionFlags = tmp.rec.optionFlags;

    // The description (spec 05 §6.6).
    const int type = rec.lessonType;
    QString typeName;
    if (type >= 3 && type <= 10)
        typeName = sh.str(7237 + type);
    else if (type == 13)
        typeName = sh.str(7247);
    else if (type == 12)
        typeName = sh.str(63751);
    else if (type == 11)
        typeName = sh.str(63753);
    const bool f5 = rec.definitionFlags[5], f6 = rec.definitionFlags[6], f3 = rec.definitionFlags[3];
    const QString kindName = f5 ? sh.str(7112) : f3 ? sh.str(7113) : f6 ? sh.str(7114) : sh.str(7110);
    const QString header = formatC(sh.str(mode == 1 ? 7251 : 7250), {(f5 || f6) ? kindName : typeName});
    const QString timeText = rec.timeLimit == 0 ? sh.str(41247) : QString::number(rec.timeLimit) + sh.str(41248);
    const QString sourceName = w.userText ? sh.str(7155) : w.sources[size_t(w.sourceIndex)].name;
    const QString body = mode == 1
        ? formatC(sh.str(7254), {sourceName, int(rec.text.size()), timeText, int(rec.targetSpeed), int(rec.maxErrors)})
        : formatC(sh.str(7252), {sourceName, int(rec.text.size() / 5), timeText, int(rec.targetSpeed), int(rec.maxErrors)});
    rec.description = header + body;

    const QString dir = se.store().customDir();
    QString file = w.edit ? w.editFile : newCustomFileName(dir, QDateTime::currentDateTime(), mode);
    QString error;
    if (file.isEmpty() || !saveCustomLesson(dir, file, rec, &error)) {
        sh.showMessage(sh.str(41226) + dir, {1}, {});
        return;
    }
    w.list.reset();
    w.dlg->close(1);
    if (w.done)
        w.done(file);
}

void showPage(const std::shared_ptr<W> &sp, std::shared_ptr<Pages> pages)
{
    W &w = *sp;
    GraphicDialog *d = w.dlg;
    Shell &sh = *w.shell;
    const int mode = modeOf(w);
    const QFont font = Fonts::font(Fonts::Dialog);
    pages->spins.clear();
    pages->hovers.clear();
    d->clearPage();
    w.list.reset();
    w.descText = w.helpText = -1;
    static const int boards[4] = {3014, 3015, 3016, 3017};
    int board = boards[w.page];
    if (w.page == 2 && mode == 1)
        board = 3020;
    if (w.page == 3 && mode == 1)
        board = 3019;
    d->setBoard(board);
    if (w.edit) {
        const Bitmap strip = sh.assets().mavis(3021);
        if (!strip.isNull())
            d->addImage(makeBitmapSprite(strip, sh.stage().palette())->image, QPoint(0, 0));
    }
    static const int defaultHelp[4] = {7506, 7503, 7505, 7504};
    const QPoint P = kPage;
    auto edit = [&](int id, const QRect &r, int *value, int max) {
        EditBox *e = d->addEdit(id, r.translated(P));
        e->setFont(font);
        e->setMaxLength(4); // numeric edits are left-aligned (ES_LEFT in the templates)
        e->setValidator([](QChar c) { return c.isDigit(); });
        e->setText(QString::number(*value));
        e->onChanged = [sp, id, value, max]() { *value = qMin(max, sp->dlg->edit(id)->text().toInt()); };
        return e;
    };
    auto spin = [&](int editId, const QRect &r, int *value, int min, int max) {
        pages->spins.push_back({editId, r, value, min, max});
        // The up/down control right of the edit.
        const QImage img = dialogs::spinImage(r.size());
        d->addImage(img, r.topLeft() + P);
    };

    switch (w.page) {
    case 0: {
        EditBox *e = d->addEdit(1319, QRect(QPoint(15, 40) + P, QSize(132, 15)));
        e->setFont(font);
        e->setMaxLength(40);
        e->setText(w.title.isEmpty() ? sh.str(7507) : w.title);
        e->onChanged = [sp]() { sp->title = sp->dlg->edit(1319)->text(); };
        d->setFocusEdit(1319);
        static const struct { int id, x, y, cat, help; } radios[4] = {
            {1179, 25, 60, 0, 7498}, {1180, 25, 74, 1, 7499}, {1198, 100, 60, 3, 7555}, {1181, 100, 74, 2, 7500}};
        for (const auto &r : radios) {
            d->addRadio(r.id, QPoint(r.x, r.y) + P);
            d->setChecked(r.id, w.category == r.cat);
            pages->hovers.push_back({QRect(r.x, r.y, 70, 17), r.help});
        }
        d->addButton(1184, QPoint(14, 202) + P);
        pages->hovers.push_back({QRect(14, 202, 84, 22), 7502});
        w.descText = d->addText(QRect(QPoint(256, 58) + P, QSize(172, 164)), describeSource(w), font, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
        // The help panel opens with STR 41225 and afterwards follows the mouse pointer only (spec 05 §6.6).
        w.helpText = d->addText(QRect(QPoint(32, 277) + P, QSize(428, 55)), sh.str(41225), font, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
        // Label 1109: the name of the selected text source (STR 7155 after OTHER TEXT).
        w.sourceLabel = d->addText(QRect(QPoint(21, 93) + P, QSize(177, 16)), w.userText ? sh.str(7155) : w.sources[size_t(w.sourceIndex)].name, font,
                                   Qt::black, Qt::AlignLeft | Qt::AlignTop);
        QStringList names;
        for (const Source &s : w.sources)
            names << s.name;
        w.list = std::make_unique<ListBox>(sh.assets(), sh.stage(), 1192, QRect(QPoint(16, 116) + P + d->origin(), QSize(202, 83)), false, 20, 1003);
        w.list->setClientHeight(62); // 4 full rows and the top of the 5th (round-7 LD11)
        w.list->setItems(names);
        w.list->setCurrentRow(w.userText ? -1 : w.sourceIndex);
        w.list->onSelectionChanged = [sp]() {
            const int row = sp->list->currentRow();
            if (row < 0 || row >= int(sp->sources.size()))
                return;
            sp->sourceIndex = row;
            sp->userText = false;
            sp->dlg->setText(sp->descText, describeSource(*sp));
            sp->dlg->setText(sp->sourceLabel, sp->sources[size_t(row)].name);
        };
        break;
    }
    case 1: {
        struct Choice { int radio, x, y, type, help, pic, px, py; };
        static const Choice choices[8] = {
            {1261, 36, 109, 3, 7466, 7517, 58, 91},   {1191, 142, 109, 6, 7467, 1190, 166, 91},  {1187, 252, 109, 4, 7468, 1193, 272, 91},
            {1189, 358, 109, 5, 7469, 1194, 379, 91}, {1199, 36, 184, 12, 1518, 1200, 58, 166},  {1197, 142, 184, 7, 7471, 1195, 166, 166},
            {7515, 252, 184, 13, 1519, 7516, 272, 166}, {1266, 358, 184, 8, 7470, 1196, 379, 166}};
        const bool standard = w.category == 0;
        const bool commonWords = standard && !w.userText && w.sources[size_t(w.sourceIndex)].code == 0x1F;
        if (!standard)
            w.type = 3;
        for (const Choice &c : choices) {
            bool enabled = standard;
            if (c.type == 12 || c.type == 13)
                enabled = enabled && commonWords;
            else if (c.type == 8)
                enabled = enabled && mode == 1;
            const Bitmap pic = sh.assets().anyBitmap(c.pic);
            if (!pic.isNull()) {
                const QImage full = makeBitmapSprite(pic, sh.stage().palette())->image;
                // A disabled picture is frame 3 of its own strip: the grey look is part of the art.
                const int frame = enabled ? 0 : 3;
                d->addImage(full.copy(0, frame * (full.height() / 4), full.width(), full.height() / 4), QPoint(c.px, c.py) + P);
            }
            d->addRadio(c.radio, QPoint(c.x, c.y) + P);
            d->setChecked(c.radio, w.type == c.type);
            d->setButtonEnabled(c.radio, enabled);
            pages->hovers.push_back({QRect(c.x, c.y, 70, 17), standard ? c.help : 7511});
        }
        w.helpText = d->addText(QRect(QPoint(32, 273) + P, QSize(428, 39)), sh.str(standard ? defaultHelp[1] : 7511), font, Qt::black,
                                Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
        break;
    }
    case 2: {
        initLimits(w);
        const bool noTime = gameWithoutTimeLimit(w.type) && w.category == 0;
        if (noTime)
            w.timeLimit = 0;
        EditBox *t = edit(1202, QRect(260, 94, 27, 20), &w.timeLimit, 900);
        t->setReadOnly(noTime);
        spin(1202, QRect(287, 94, 30, 20), &w.timeLimit, 0, 900);
        edit(1203, QRect(260, 131, 27, 20), &w.maxErrors, 255);
        spin(1203, QRect(287, 131, 30, 20), &w.maxErrors, 0, 255);
        EditBox *l = edit(1003, QRect(260, 167, 27, 20), &w.length, 999);
        l->setReadOnly(fixedLength(w));
        spin(1003, QRect(287, 167, 30, 20), &w.length, 0, 999);
        pages->hovers.push_back({QRect(260, 94, 57, 20), noTime ? 7475 : 7476});
        pages->hovers.push_back({QRect(260, 131, 57, 20), 7477});
        pages->hovers.push_back({QRect(260, 167, 57, 20), fixedLength(w) ? 7478 : (mode == 1 ? 7479 : 7480)});
        w.helpText = d->addText(QRect(QPoint(32, 277) + P, QSize(428, 55)), sh.str(defaultHelp[2]), font, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
        break;
    }
    case 3: {
        initGoals(w);
        edit(1212, QRect(273, 135, 27, 20), &w.speed, 999);
        spin(1212, QRect(300, 135, 39, 20), &w.speed, 0, 999);
        edit(1216, QRect(273, 170, 27, 20), &w.accuracy, 100);
        spin(1216, QRect(300, 170, 39, 20), &w.accuracy, 0, 100);
        pages->hovers.push_back({QRect(273, 135, 66, 20), mode == 1 ? 7472 : 7473});
        pages->hovers.push_back({QRect(273, 170, 66, 20), 7474});
        w.helpText = d->addText(QRect(QPoint(32, 280) + P, QSize(428, 52)), sh.str(defaultHelp[3]), font, Qt::black, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap);
        break;
    }
    }

    // Frame buttons (window coordinates).
    d->addButton(1259, QPoint(194, 384));
    d->addButton(w.page == 3 ? 1215 : 1260, QPoint(290, 384));
    d->addButton(1265, QPoint(420, 384));
    d->setButtonEnabled(1259, w.page > 0);
    d->clearFocus(); // the focus follows the pointer: no button is focused by default
    w.hoverHelp = 0;
    sh.scheduleHoverRefresh(); // buttons of the new page under a resting pointer react at once (WZ-N)
}

} // namespace

void openCustomWizard(Shell &shell, const CustomFile *editing, std::function<void(const QString &)> done)
{
    if (!shell.session())
        return;
    auto w = std::make_shared<W>();
    w->shell = &shell;
    w->done = std::move(done);
    w->category = 0;
    fillSources(*w);
    w->title = shell.str(7507);
    if (editing) {
        w->edit = true;
        w->editFile = editing->fileName;
        w->base = editing->lesson;
        w->type = editing->lesson.lessonType == 11 ? 3 : editing->lesson.lessonType;
        w->userText = false;
    }
    auto *d = new GraphicDialog(shell, 3014);
    w->dlg = d;
    d->setCloseOnButton(false);
    d->setCancelResult(0);
    d->beginPage();
    auto pages = std::make_shared<Pages>();

    d->setOnButton([w, pages](int id) {
        W &st = *w;
        switch (id) {
        case 1179: case 1180: case 1181: case 1198: {
            const int cat = id == 1179 ? 0 : id == 1180 ? 1 : id == 1181 ? 2 : 3;
            if (cat != st.category) {
                st.category = cat;
                st.userText = false;
                fillSources(st);
                st.type = 3;
            }
            showPage(w, pages);
            break;
        }
        case 1184: {
            // "Other Text...": a text file of the user's own.
            Shell &sh = *st.shell;
            QString filter = sh.str(7459).section(QLatin1Char('|'), 0, 0);
            if (filter.isEmpty())
                filter = QStringLiteral("Text Files (*.txt)");
            // The dialog opens in the process's current directory, i.e. the custom-lessons folder (spec 05 §6.6).
            const QString path = sh.chooseFile(sh.str(7463), filter, false, sh.session()->store().customDir());
            // Whenever the dialog closes (pick, Cancel, rejected file) the pointer goes to the centre of the button.
            const QPoint button = st.dlg->origin() + kPage + QPoint(73, 213);
            struct Warp {
                Shell &s;
                QPoint p;
                ~Warp() { emit s.warpCursorRequested(p); }
            } warp{sh, button};
            if (path.isEmpty())
                break;
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly))
                break;
            QByteArray raw = f.readAll();
            if (raw.size() > 4995) {
                sh.showMessage(sh.str(7404), {1}, {});
                raw.truncate(4995);
            }
            const int mode = modeOf(st);
            QString text;
            for (const char b : std::as_const(raw)) {
                const uchar c = uchar(b);
                const bool keep = mode == 1 ? ((c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '\r') : ((c >= 0x20 && c < 0x7F) || c == '\r');
                if (keep)
                    text += QChar(c);
            }
            // Leading blanks go; the file's line end stays as one trailing CR (round-7 D.1).
            while (!text.isEmpty() && text.front().isSpace())
                text.remove(0, 1);
            while (text.endsWith(QLatin1Char(' ')))
                text.chop(1);
            if (text.isEmpty()) {
                sh.showMessage(sh.str(7260), {1}, {});
                break;
            }
            if (text.size() * 2 < raw.size()) {
                sh.showMessage(sh.str(7481), {1}, {});
                break;
            }
            st.userText = true;
            st.userTextValue = text;
            st.category = 0;
            fillSources(st);
            st.userText = true;
            if (st.list)
                st.list->setCurrentRow(-1);
            st.dlg->setText(st.descText, sh.str(41224)); // the user-text description
            st.dlg->setText(st.sourceLabel, sh.str(7155));
            break;
        }
        case 1261: case 1191: case 1187: case 1189: case 1199: case 1197: case 7515: case 1266: {
            static const QHash<int, int> types = {{1261, 3}, {1191, 6}, {1187, 4}, {1189, 5}, {1199, 12}, {1197, 7}, {7515, 13}, {1266, 8}};
            st.type = types.value(id, 3);
            showPage(w, pages);
            break;
        }
        case 1259:
            if (st.page > 0) {
                --st.page;
                showPage(w, pages);
            }
            break;
        case 1260:
            if (st.page < 3) {
                ++st.page;
                showPage(w, pages);
            }
            break;
        case 1215:
            finishWizard(w);
            break;
        case 1265:
            st.list.reset();
            st.dlg->close(0);
            break;
        default:
            break;
        }
    });
    d->setOnHover([w](int) {});
    d->pressHook = [w, pages](const QPoint &p, Qt::MouseButton b) {
        W &st = *w;
        if (st.list && st.list->mousePress(p, b, st.shell->now()))
            return true;
        for (const Spin &s : pages->spins) {
            const QRect r = s.rect.translated(kPage + st.dlg->origin());
            if (r.contains(p)) {
                const int step = p.y() < r.center().y() ? 1 : -1;
                *s.value = qBound(s.min, *s.value + step, s.max);
                if (EditBox *e = st.dlg->edit(s.editId))
                    e->setText(QString::number(*s.value));
                return true;
            }
        }
        return false;
    };
    d->releaseHook = [w](const QPoint &p) { return w->list && w->list->mouseRelease(p); };
    d->moveHook = [w, pages](const QPoint &p) {
        W &st = *w;
        if (st.list)
            st.list->mouseMove(p); // it always reports "handled"; the help text still follows the pointer
        static const int defaultHelp[4] = {0, 7503, 7505, 7504}; // page 0 shows nothing off a control
        int help = defaultHelp[st.page];
        const QPoint rel = p - kPage - st.dlg->origin();
        // The title edit is a plain system edit: it reports no hover, the panel stays as it is.
        if (st.page == 0 && QRect(15, 40, 132, 15).contains(rel))
            return false;
        for (const auto &h : pages->hovers)
            if (h.first.contains(rel))
                help = h.second;
        if (st.page == 0 && st.list && st.list->rect().contains(p))
            help = 7501;
        if (st.page == 0) {
            // The panel opens with STR 41225 and only changes when the pointer moves onto a control, and back
            // to blank when it leaves it (round-8 LD6b).
            if (help != st.hoverHelp) {
                st.hoverHelp = help;
                setHelp(st, help);
            }
            return false;
        }
        setHelp(st, help);
        return false;
    };
    d->setOnKey([w](QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape) {
            w->list.reset();
            w->dlg->close(0);
            return true;
        }
        return w->list && w->list->keyPress(e);
    });
    d->removeHook = [w]() { w->list.reset(); };
    showPage(w, pages);
    d->open();
    if (shell.prefs().voice && !shell.onceKeySet(QStringLiteral("CustomWizard"))) {
        shell.setOnceKey(QStringLiteral("CustomWizard"));
        shell.playVoiceId(3375);
    }
}

} // namespace qe
