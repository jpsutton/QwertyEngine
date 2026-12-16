// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/ScreenScript.h"

#include <QRegularExpression>

#include <optional>

namespace qe {

namespace {

struct Line {
    QString raw;
    QStringList tokens;
    QString keyword() const { return tokens.isEmpty() ? QString() : tokens.first(); }
};

// A token starting with a double quote is the text between the first and second quote.
QString unquote(const QString &token)
{
    if (!token.startsWith(QLatin1Char('"')))
        return token;
    const int end = token.indexOf(QLatin1Char('"'), 1);
    return token.mid(1, end < 0 ? -1 : end - 1);
}

bool isNumber(const QString &s)
{
    if (s.isEmpty())
        return false;
    for (QChar c : s) {
        if (!c.isDigit())
            return false;
    }
    return true;
}

// "a,b" or "a,b,c": decimal digits only (a leading minus is tolerated).
std::optional<QList<int>> numbers(const QString &token, int count)
{
    const QStringList parts = token.split(QLatin1Char(','));
    if (parts.size() != count)
        return std::nullopt;
    QList<int> out;
    for (const QString &p : parts) {
        bool ok = false;
        const int v = p.toInt(&ok);
        if (!ok)
            return std::nullopt;
        out.append(v);
    }
    return out;
}

class Reader
{
public:
    explicit Reader(const QString &text)
    {
        // A line is read up to the CR; an empty line is indistinguishable from the
        // end of the file for the original's reader, so it ends the script.
        const QStringList lines = QString(text).replace(QStringLiteral("\r\n"), QStringLiteral("\n")).split(QLatin1Char('\n'));
        for (const QString &l : lines) {
            const QString t = l.trimmed();
            if (t.isEmpty())
                break;
            Line line;
            line.raw = l;
            line.tokens = t.split(QRegularExpression(QStringLiteral("[ \\t]+")), Qt::SkipEmptyParts);
            m_lines.append(line);
        }
    }

    bool atEnd() const { return m_pos >= m_lines.size(); }
    const Line *peek() const { return atEnd() ? nullptr : &m_lines[m_pos]; }
    // Consume the next line when its keyword is `keyword`.
    const Line *take(const char *keyword)
    {
        if (atEnd() || m_lines[m_pos].keyword() != QLatin1String(keyword))
            return nullptr;
        return &m_lines[m_pos++];
    }
    const Line *next() { return atEnd() ? nullptr : &m_lines[m_pos++]; }
    QStringList rest() const
    {
        QStringList out;
        for (qsizetype i = m_pos; i < m_lines.size(); ++i)
            out.append(m_lines[i].raw.trimmed());
        return out;
    }

private:
    QList<Line> m_lines;
    qsizetype m_pos = 0;
};

struct ParseFailure {
    QString why;
};

[[noreturn]] void fail(const QString &why)
{
    throw ParseFailure{why};
}

QString arg(const Line &line, int i)
{
    return i < line.tokens.size() ? line.tokens[i] : QString();
}

// HELP a [b]
void readHelp(Reader &r, ScreenScript &s)
{
    if (const Line *l = r.take("HELP")) {
        s.help.present = true;
        s.help.stringId = arg(*l, 1).toInt();
        s.help.bitmap = arg(*l, 2).toInt();
    }
}

void readMavisBoard(Reader &r, ScreenScript &s)
{
    if (const Line *l = r.take("MAVSAYSBKG")) {
        s.hasMavisBoard = true;
        s.mavisBoard = arg(*l, 1).toInt();
    }
}

// name bitmap w,h x,y (YES_HIGHLIGHT|NO_HIGHLIGHT) [action [SHOW|HIDE]]
ButtonDef readButtonArgs(const Line &l, int first, bool screenButton)
{
    ButtonDef b;
    b.name = arg(l, first);
    const QString bitmap = arg(l, first + 1);
    if (isNumber(bitmap))
        b.bitmapId = bitmap.toInt();
    else
        b.bitmapFile = unquote(bitmap);
    const auto size = numbers(arg(l, first + 2), 2);
    const auto pos = numbers(arg(l, first + 3), 2);
    if (!size || !pos)
        fail(QStringLiteral("bad size or position in: %1").arg(l.raw.trimmed()));
    b.size = QSize((*size)[0], (*size)[1]);
    b.pos = QPoint((*pos)[0], (*pos)[1]);
    const QString hl = arg(l, first + 4);
    if (hl == QLatin1String("YES_HIGHLIGHT"))
        b.highlight = true;
    else if (hl != QLatin1String("NO_HIGHLIGHT") && screenButton)
        fail(QStringLiteral("button without YES_HIGHLIGHT or NO_HIGHLIGHT: %1").arg(l.raw.trimmed()));
    QString action = arg(l, first + 5);
    QString visibility = arg(l, first + 6);
    if (visibility.isEmpty() && (action == QLatin1String("SHOW") || action == QLatin1String("HIDE"))) {
        visibility = action;
        action.clear();
    }
    b.action = unquote(action);
    b.hidden = visibility == QLatin1String("HIDE");
    return b;
}

// BUTTON line, then [POPUP ...] [TIP "x" | RES_TIP id]
ButtonDef readScreenButton(Reader &r, const Line &buttonLine)
{
    ButtonDef b = readButtonArgs(buttonLine, 1, true);
    if (const Line *p = r.take("POPUP")) {
        const auto size = numbers(arg(*p, 2), 2);
        const auto pos = numbers(arg(*p, 3), 2);
        if (!size || !pos)
            fail(QStringLiteral("bad POPUP: %1").arg(p->raw.trimmed()));
        b.hasPopup = true;
        b.popupBitmap = arg(*p, 1).toInt();
        b.popupSize = QSize((*size)[0], (*size)[1]);
        b.popupPos = QPoint((*pos)[0], (*pos)[1]);
    }
    if (const Line *t = r.take("TIP"))
        b.tipName = unquote(arg(*t, 1));
    else if (const Line *t2 = r.take("RES_TIP"))
        b.tipId = arg(*t2, 1).toInt();
    return b;
}

void readControls(Reader &r, ScreenScript &s)
{
    for (;;) {
        const Line *l = r.peek();
        if (!l)
            return;
        const QString kw = l->keyword();
        ControlDef c;
        if (kw == QLatin1String("BUTTON") || kw == QLatin1String("RADIOBUTTON")) {
            r.next();
            c.kind = kw == QLatin1String("BUTTON") ? ControlDef::Kind::Button : ControlDef::Kind::RadioButton;
            c.button = readButtonArgs(*l, 1, false);
            // The name of a control button must be a number: the control id and the bitmap id.
            bool ok = false;
            c.id = c.button.name.toInt(&ok);
            if (!ok)
                fail(QStringLiteral("control button name is not a number: %1").arg(l->raw.trimmed()));
        } else if (kw == QLatin1String("LISTBOX") || kw == QLatin1String("TEXT") || kw == QLatin1String("EDIT")) {
            r.next();
            c.kind = kw == QLatin1String("LISTBOX") ? ControlDef::Kind::ListBox
                : kw == QLatin1String("TEXT")       ? ControlDef::Kind::Text
                                                     : ControlDef::Kind::Edit;
            c.id = arg(*l, 1).toInt();
            int at = 2;
            if (arg(*l, at) == QLatin1String("COLOR"))
                at += 2; // parsed but unused by the framework
            const auto pos = numbers(arg(*l, at), 2);
            const auto size = numbers(arg(*l, at + 1), 2);
            if (!pos || !size)
                fail(QStringLiteral("bad control geometry: %1").arg(l->raw.trimmed()));
            c.rect = QRect((*pos)[0], (*pos)[1], (*size)[0], (*size)[1]);
            c.sorted = arg(*l, at + 2) == QLatin1String("SORT");
        } else {
            return; // not a control line: the section ends
        }
        s.controls.append(c);
    }
}

void readScreen(Reader &r, ScreenScript &s)
{
    readHelp(r, s);
    readMavisBoard(r, s);
    if (const Line *l = r.take("BACKGROUND")) {
        const QString v = arg(*l, 1);
        if (isNumber(v))
            s.backgroundId = v.toInt();
        else
            s.backgroundFile = unquote(v);
    }
    if (const Line *l = r.take("MENU"))
        s.menuScript = unquote(arg(*l, 1));
    if (const Line *l = r.take("VOICEOVER")) {
        s.voiceOver.present = true;
        s.voiceOver.clip = unquote(arg(*l, 1));
        const QString when = arg(*l, 2);
        if (when != QLatin1String("FIRST") && when != QLatin1String("EVERY"))
            fail(QStringLiteral("VOICEOVER needs FIRST or EVERY: %1").arg(l->raw.trimmed()));
        s.voiceOver.every = when == QLatin1String("EVERY");
    } else if (const Line *l2 = r.take("VOICEOVER_RES")) {
        s.voiceOver.present = true;
        s.voiceOver.clipId = arg(*l2, 1).toInt();
        const QString when = arg(*l2, 2);
        if (when != QLatin1String("FIRST") && when != QLatin1String("EVERY"))
            fail(QStringLiteral("VOICEOVER_RES needs FIRST or EVERY: %1").arg(l2->raw.trimmed()));
        s.voiceOver.every = when == QLatin1String("EVERY");
    }
    while (const Line *l = r.take("BUTTON"))
        s.buttons.append(readScreenButton(r, *l));
    if (const Line *l = r.take("EXTENSION"))
        s.extension = unquote(arg(*l, 1));
}

void readExtension(Reader &r, ScreenScript &s)
{
    readHelp(r, s);
    readMavisBoard(r, s);
    const Line *f = r.take("FEATURE");
    if (!f)
        fail(QStringLiteral("EXTENSION script has no FEATURE line"));
    s.feature = unquote(arg(*f, 1));
    if (const Line *z = r.take("SIZE"))
        s.fullScreen = arg(*z, 1) == QLatin1String("FULLSCREEN");
    if (const Line *l = r.take("MENU"))
        s.menuScript = unquote(arg(*l, 1));
    if (r.take("CONTROLS")) {
        s.hasControls = true;
        readControls(r, s);
    }
}

void readTransition(Reader &r, ScreenScript &s)
{
    readHelp(r, s);
    readMavisBoard(r, s);
    if (const Line *l = r.take("SMACKER"))
        s.smacker = unquote(arg(*l, 1));
    else if (const Line *l2 = r.take("FLIC"))
        s.flic = unquote(arg(*l2, 1));
    else
        fail(QStringLiteral("TRANSITION has neither SMACKER nor FLIC"));
    if (const Line *w = r.take("WAVE")) {
        int at = 1;
        if (arg(*w, at) == QLatin1String("FROMDISK")) {
            s.waveFromDisk = true;
            ++at;
        }
        s.wave = unquote(arg(*w, at));
        s.waveLoop = arg(*w, at + 1) == QLatin1String("LOOP");
    }
    if (const Line *l = r.take("RESULT"))
        s.result = unquote(arg(*l, 1));
}

void readMenu(Reader &r, ScreenScript &s)
{
    MenuDef &m = s.menu;
    m.name = s.name;
    const Line *bar = r.take("MENUBAR");
    if (!bar)
        fail(QStringLiteral("MENU script has no MENUBAR line"));
    m.barName = arg(*bar, 1);
    m.barBitmap = arg(*bar, 2).toInt();
    const auto barPos = numbers(arg(*bar, 3), 2);
    if (!barPos)
        fail(QStringLiteral("bad MENUBAR position"));
    m.barPos = QPoint((*barPos)[0], (*barPos)[1]);

    while (const Line *sm = r.take("SUBMENU")) {
        SubMenuDef def;
        def.name = arg(*sm, 1);
        def.bitmapId = arg(*sm, 2).toInt();
        const auto pos = numbers(arg(*sm, 3), 2);
        const auto size = numbers(arg(*sm, 4), 2);
        if (!pos || !size)
            fail(QStringLiteral("bad SUBMENU: %1").arg(sm->raw.trimmed()));
        def.pos = QPoint((*pos)[0], (*pos)[1]);
        def.size = QSize((*size)[0], (*size)[1]);
        def.action = unquote(arg(*sm, 5));
        // MENUITEM lines are only read when the action is POPUP.
        if (def.action == QLatin1String("POPUP")) {
            while (const Line *mi = r.take("MENUITEM")) {
                MenuItemDef item;
                item.name = arg(*mi, 1);
                item.bitmapId = arg(*mi, 2).toInt();
                const auto isz = numbers(arg(*mi, 3), 2);
                if (!isz)
                    fail(QStringLiteral("bad MENUITEM: %1").arg(mi->raw.trimmed()));
                item.size = QSize((*isz)[0], (*isz)[1]);
                item.action = unquote(arg(*mi, 4));
                def.items.append(item);
            }
        }
        m.subMenus.append(def);
    }
    if (const Line *tb = r.take("TITLEBAR")) {
        m.hasTitleBar = true;
        m.titleName = arg(*tb, 1);
        m.titleBitmap = arg(*tb, 2).toInt();
        const auto pos = numbers(arg(*tb, 3), 2);
        if (!pos)
            fail(QStringLiteral("bad TITLEBAR position"));
        m.titlePos = QPoint((*pos)[0], (*pos)[1]);
        while (const Line *b = r.take("BUTTON"))
            m.titleButtons.append(readScreenButton(r, *b));
    }
}

} // namespace

ScreenScript parseScreenScript(const QString &text)
{
    ScreenScript s;
    Reader r(text);
    try {
        const Line *first = r.next();
        if (!first)
            fail(QStringLiteral("empty script"));
        const QString kw = first->keyword();
        s.name = arg(*first, 1);
        if (kw == QLatin1String("SCREEN")) {
            s.type = ScreenScript::Type::Screen;
            readScreen(r, s);
        } else if (kw == QLatin1String("EXTENSION")) {
            s.type = ScreenScript::Type::Extension;
            readExtension(r, s);
        } else if (kw == QLatin1String("TRANSITION")) {
            s.type = ScreenScript::Type::Transition;
            readTransition(r, s);
        } else if (kw == QLatin1String("MENU")) {
            s.type = ScreenScript::Type::Menu;
            readMenu(r, s);
        } else if (kw == QLatin1String("DIALOG")) {
            fail(QStringLiteral("DIALOG scripts are not supported"));
        } else {
            fail(QStringLiteral("unknown script type %1").arg(kw));
        }
        s.ok = true;
    } catch (const ParseFailure &f) {
        s.error = f.why;
    }
    s.unparsedLines = r.rest();
    return s;
}

QString scriptObjectName(const QString &fileName)
{
    QString n = fileName;
    n.replace(QLatin1Char('\\'), QLatin1Char('/'));
    n = n.mid(n.lastIndexOf(QLatin1Char('/')) + 1);
    const int dot = n.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? n.left(dot) : n;
}

} // namespace qe
