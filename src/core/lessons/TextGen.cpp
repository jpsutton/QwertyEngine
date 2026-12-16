// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/TextGen.h"

#include "lessons/Curriculum.h"
#include "users/Archive.h"

#include <algorithm>

namespace qe {

const char *const kTypingKeyOrder = "asdfjkl;eigh'urtyqwopvbnmzxc.,YA?\":!1234567890@#$%^&*()-_+={}[]<>/";
const char *const kTenKeyOrder = "4567891230.";

namespace {

const QString kHardBreak = QString(QChar(0x1F)) + QLatin1Char('@');

int lengthFor(int target, int ageGroup)
{
    // Generated text lengths scale by age group: youth x0.6, teen x0.8, adult x1.0.
    if (ageGroup == 0)
        return int(target * 0.6);
    if (ageGroup == 1)
        return int(target * 0.8);
    return target;
}

} // namespace

QString TextGenerator::knownKeys(int mode, int knownCount)
{
    const QString order = QString::fromLatin1(mode ? kTenKeyOrder : kTypingKeyOrder);
    return order.left(qBound(0, knownCount, int(order.size())));
}

QString TextGenerator::unknownKeys(int mode, int knownCount)
{
    const QString order = QString::fromLatin1(mode ? kTenKeyOrder : kTypingKeyOrder);
    return order.mid(qBound(0, knownCount, int(order.size())));
}

bool isKnownChar(QChar c, const QString &known)
{
    if (c == QLatin1Char(' ') || c == QLatin1Char('\r') || c == QChar(0xB6))
        return true;
    if (c.isUpper()) {
        // Capitals H I J K L M N O P U Y are typed with the left shift (pseudo-key Y), the others with the right (A).
        const bool leftShift = QStringLiteral("HIJKLMNOPUY").contains(c);
        return known.contains(leftShift ? QLatin1Char('Y') : QLatin1Char('A')) && known.contains(c.toLower());
    }
    return known.contains(c);
}

QString TextGenerator::keywordForCode(int code)
{
    switch (code) {
    case 0x00: return QStringLiteral("500_WORDS");
    case 0x01: return QStringLiteral("CLASSIC_LIT");
    case 0x02: return QStringLiteral("FAMOUS_QUOTES");
    case 0x03: return QStringLiteral("HURDLE_WORDS");
    case 0x04: return QStringLiteral("NUMBER_PRACTICE");
    case 0x05: return QStringLiteral("SYMBOL_TEXT");
    case 0x06: return QStringLiteral("BUSINESS");
    case 0x07: return QStringLiteral("FUN_FACTS");
    case 0x1F: return QStringLiteral("COMMON_WORDS");
    case 0x20: return QStringLiteral("MISTYPED_WORDS");
    default: break;
    }
    if (code >= 9 && code <= 20)
        return QStringLiteral("TRANSCRIPTION:%1").arg(code - 8);
    if (code >= 21 && code <= 30)
        return QStringLiteral("DICTATION:%1").arg(code - 20);
    return QString();
}

QString TextGenerator::pickEntry(const QByteArray &raw)
{
    if (raw.isEmpty())
        return QString();
    const int off = m_rng.below(int(raw.size()));
    const int start = off == 0 ? 0 : int(raw.lastIndexOf('\x07', off - 1)) + 1;
    int end = int(raw.indexOf('\x07', start));
    if (end < 0)
        end = int(raw.size());
    QByteArray entry = raw.mid(start, end - start);
    while (entry.endsWith('\0'))
        entry.chop(1);
    return fromWindows1252(entry);
}

QString TextGenerator::randomWords(int listId, int target)
{
    const QByteArray raw = m_lists(listId);
    if (raw.isEmpty() || target <= 0)
        return QString();
    QString text;
    int guard = 0;
    while (text.size() < target && guard++ < 100000) {
        const QString e = pickEntry(raw);
        if (e.isEmpty())
            continue;
        text += e + QLatin1Char(' ');
    }
    // Whole entries only: the text is not cut to the target, only its final blank is removed (spec 04 §5.1).
    if (text.endsWith(QLatin1Char(' ')))
        text.chop(1);
    return text;
}

QString TextGenerator::entries(int listId, int target)
{
    const QByteArray raw = m_lists(listId);
    if (raw.isEmpty())
        return QString();
    QString text;
    int guard = 0;
    // One length-weighted random entry per step (spec 04 §5.1): the original's
    // keep-the-shortest loop re-uses one offset, so it returns that one entry.
    while (text.size() < target && guard++ < 10000) {
        const QString e = pickEntry(raw);
        if (e.isEmpty())
            continue;
        text += e + kHardBreak;
    }
    if (text.endsWith(kHardBreak))
        text.chop(kHardBreak.size());
    return text;
}

QString TextGenerator::numeric(const TextRequest &req, int target)
{
    QString alphabet = knownKeys(1, req.knownCount);
    if (alphabet.isEmpty() || req.f19)
        alphabet = QString::fromLatin1(kTenKeyOrder);
    if (alphabet.contains(QLatin1Char('.')))
        alphabet += QStringLiteral("..");
    if (!req.f19 && req.level == 0 && target > 1000)
        target = 60;
    const int L = 4 + 2 * req.level;
    QString text;
    QChar previous;
    while (text.size() < target) {
        const int remaining = target - int(text.size());
        int groupSize = qMin(m_rng.range(L / 2 + 1, L), remaining);
        bool dotUsed = false;
        QString group;
        int guard = 0;
        while (groupSize > 0 && guard++ < 1000) {
            const QChar c = alphabet[m_rng.below(int(alphabet.size()))];
            if (c == previous && m_rng.range(0, 3) == 0)
                continue; // a repeat is rejected with probability 1/4
            auto drawNonDot = [&]() {
                QChar d;
                do {
                    d = alphabet[m_rng.below(int(alphabet.size()))];
                } while (d == QLatin1Char('.'));
                return d;
            };
            if (c == QLatin1Char('.')) {
                // Only inside a group, once, with at least three characters left; then
                // exactly two more characters follow.
                if (group.isEmpty() || dotUsed || groupSize < 3)
                    continue;
                group += c;
                dotUsed = true;
                --groupSize;
                for (int k = 0; k < 2 && groupSize > 0; ++k, --groupSize)
                    group += drawNonDot();
                previous = group.back();
                continue;
            }
            if (c == QLatin1Char('0')) {
                // A 0 starts a group as "0." plus two more characters; elsewhere it
                // consumes a position without any output (a quirk of the original).
                if (!group.isEmpty() || dotUsed || !alphabet.contains(QLatin1Char('.'))) {
                    if (!group.isEmpty() || dotUsed)
                        --groupSize;
                    else {
                        group += c;
                        previous = c;
                        --groupSize;
                    }
                    continue;
                }
                group += QStringLiteral("0.");
                dotUsed = true;
                groupSize -= 2;
                for (int k = 0; k < 2 && groupSize > 0; ++k, --groupSize)
                    group += drawNonDot();
                previous = group.back();
                continue;
            }
            group += c;
            previous = c;
            --groupSize;
        }
        text += group + QLatin1Char(' ');
    }
    return text.trimmed();
}

QString TextGenerator::dictionary(const TextRequest &req, int target)
{
    static const int ids[3][2] = {{9074, 9075}, {9076, 9077}, {9078, 9079}};
    static const int maxLen[3][2] = {{8, 12}, {10, 12}, {12, 15}};
    const int age = qBound(0, req.ageGroup, 2);
    // Youth switches to the capitalised list at chapter 11; teen and adult too.
    const int which = req.chapter < 11 ? 0 : 1;
    const QByteArray raw = m_lists(ids[age][which]);
    if (raw.isEmpty())
        return QString();
    const int maxWord = maxLen[age][which];

    // Rules in order (spec 04 §5.3).
    QString unknown = unknownKeys(0, req.knownCount);
    QString focus = (!req.normalFlag && req.chapter != 11 && req.chapter != 12) ? req.keys : req.weakLetters;
    if (req.chapter < 6)
        focus = knownKeys(0, req.knownCount);
    if (req.f19 && req.f23) {
        if (focus.isEmpty())
            focus = QString::fromLatin1(kTypingKeyOrder);
        unknown.clear();
        target = lengthFor(target, req.ageGroup);
    }
    const int required = req.f19 ? 0 : 1;

    auto forbidden = [&](const QString &w) {
        for (const QChar c : w) {
            if (c.isUpper()) {
                const bool leftShift = QStringLiteral("HIJKLMNOPUY").contains(c);
                if (unknown.contains(leftShift ? QLatin1Char('Y') : QLatin1Char('A')) || unknown.contains(c.toLower()))
                    return true;
            } else if (unknown.contains(c)) {
                return true;
            }
        }
        return false;
    };
    auto focusCount = [&](const QString &w) {
        int n = 0;
        for (const QChar c : w) {
            if (focus.contains(c, Qt::CaseInsensitive))
                ++n;
        }
        return n;
    };

    // Chapter 11 only: scanning starts at the first entry beginning with H.
    int lowest = 0;
    bool rejectFrom11 = req.chapter == 11;
    if (rejectFrom11) {
        int pos = 0;
        while (pos < raw.size()) {
            if (raw[pos] == 'H') {
                lowest = pos;
                break;
            }
            const int next = int(raw.indexOf('\x07', pos));
            if (next < 0)
                break;
            pos = next + 1;
        }
    }

    QString text, previous;
    int guard = 0;
    while (text.size() < target && guard++ < 400000) {
        const int off = lowest + m_rng.below(int(raw.size()) - lowest);
        const int start = off == 0 ? 0 : int(raw.lastIndexOf('\x07', off - 1)) + 1;
        int end = int(raw.indexOf('\x07', start));
        if (end < 0)
            end = int(raw.size());
        QByteArray eb = raw.mid(start, end - start);
        while (eb.endsWith('\0'))
            eb.chop(1);
        const QString word = fromWindows1252(eb);
        if (word.isEmpty() || word == previous || word.size() > maxWord)
            continue;
        if (rejectFrom11 && QStringLiteral("ABCDEFGQRSTVWXZ").contains(word[0]))
            continue;
        // score(word): the focus characters it holds, 0 when it also holds a forbidden one (spec 04 §5.3);
        // with requiredCount 0 (every F19 item) every word passes.
        const int n = focusCount(word);
        const int score = (n > 0 && forbidden(word)) ? 0 : n;
        if (score < required)
            continue;
        text += word + QLatin1Char(' ');
        previous = word;
    }
    if (text.endsWith(QLatin1Char(' ')))
        text.chop(1);
    return text;
}

QString TextGenerator::sentences(const TextRequest &req, int target)
{
    static const int base[3] = {9155, 9140, 9124};
    const int listId = base[qBound(0, req.ageGroup, 2)] + req.chapter;
    const QByteArray raw = m_lists(listId);
    QStringList pool = splitList(raw);
    if (pool.isEmpty())
        return QString();
    // Shuffle, take up to 10.
    for (int i = int(pool.size()) - 1; i > 0; --i)
        pool.swapItemsAt(i, m_rng.below(i + 1));
    pool = pool.mid(0, 10);
    if (req.chapter < 14) {
        QString weak = req.weakLetters;
        if (weak.isEmpty())
            weak = req.chapter == 11 ? QStringLiteral("hijklmnopuy") : QStringLiteral("abcdefgrstvwxz");
        auto rank = [&](const QString &s) {
            int n = 0;
            for (const QChar c : s) {
                if (weak.contains(c, Qt::CaseInsensitive))
                    ++n;
            }
            return s.isEmpty() ? 0.0 : 100.0 * n / double(s.size());
        };
        std::stable_sort(pool.begin(), pool.end(), [&](const QString &a, const QString &b) { return rank(a) > rank(b); });
    }
    const QString sep = req.spacingTwo ? QStringLiteral("  ") : QStringLiteral(" ");
    QString text;
    for (const QString &s : std::as_const(pool)) {
        if (text.size() >= target)
            break;
        if (req.ageGroup >= 1 && !text.isEmpty() && text.size() + sep.size() + s.size() > target * 1.3)
            break;
        if (!text.isEmpty())
            text += sep;
        text += s;
    }
    return text;
}

GeneratedText TextGenerator::postProcess(const QString &raw, bool spacingTwo, bool columnLayout)
{
    GeneratedText out;
    QString t;
    const QChar esc(0x1F);
    for (int i = 0; i < raw.size(); ++i) {
        const QChar c = raw[i];
        if (c != esc) {
            t += c;
            continue;
        }
        if (i + 1 >= raw.size())
            break;
        const QChar code = raw[++i];
        if (code == QLatin1Char('@')) {
            t += QLatin1Char('\r');
        } else if (code == QLatin1Char('A')) {
            // A sentence break; deleted when a hard break follows it directly.
            if (i + 2 < raw.size() && raw[i + 1] == esc && raw[i + 2] == QLatin1Char('@'))
                continue;
            t += spacingTwo ? QStringLiteral("  ") : QStringLiteral(" ");
        } else if (code == QLatin1Char('~')) {
            out.checkpoints.append(int(t.size()));
        } else if (code == QLatin1Char('{')) {
            const int end = int(raw.indexOf(QLatin1Char('}'), i));
            if (end > 0) {
                out.cues.append({int(t.size()), raw.mid(i + 1, end - i - 1)});
                i = end;
            }
        } else if (code == QChar(0)) {
            while (t.endsWith(QLatin1Char(' ')))
                t.chop(1);
            break;
        }
    }
    if (spacingTwo) {
        // Every ". " (a period followed by exactly one space) gets an extra space.
        QString spaced;
        for (int i = 0; i < t.size(); ++i) {
            spaced += t[i];
            if (t[i] == QLatin1Char('.') && i + 1 < t.size() && t[i + 1] == QLatin1Char(' ')
                && !(i + 2 < t.size() && t[i + 2] == QLatin1Char(' '))) {
                spaced += QLatin1Char(' ');
                // Positions recorded after this point move by one.
                for (int &cp : out.checkpoints)
                    if (cp > int(spaced.size()) - 1)
                        ++cp;
                for (DictationCue &cue : out.cues)
                    if (cue.position > int(spaced.size()) - 1)
                        ++cue.position;
            }
        }
        t = spaced;
    }
    if (columnLayout) {
        QString col;
        bool inSpace = false;
        for (const QChar c : t) {
            if (c == QLatin1Char(' ')) {
                if (!inSpace)
                    col += QLatin1Char('\r');
                inSpace = true;
            } else {
                col += c;
                inSpace = false;
            }
        }
        t = col;
    }
    out.text = t;
    return out;
}

GeneratedText TextGenerator::generate(const TextRequest &req)
{
    QString raw;
    GeneratedText hiddenInfo;
    if (!req.textIsSource) {
        raw = req.source;
    } else {
        const QString kw = req.source;
        const int target = lengthFor(req.length, req.ageGroup);
        const bool ten = req.mode == 1;
        auto paragraphId = [&] { return req.ageGroup == 2 ? 9080 : req.ageGroup == 1 ? 9081 : 9082; };
        if (kw == QLatin1String("500_WORDS")) {
            raw = randomWords(9019, req.length);
        } else if (kw == QLatin1String("CLASSIC_LIT")) {
            QString text;
            int guard = 0;
            while (text.size() < req.length && guard++ < 1000) {
                int id;
                do {
                    id = m_rng.range(9030, 9041);
                } while (id == m_lastClassic && guard < 50);
                m_lastClassic = id;
                const QStringList parts = splitList(m_lists(id));
                if (parts.size() < 2)
                    continue;
                if (!text.isEmpty())
                    text += kHardBreak;
                text += QStringList(parts.mid(1)).join(QLatin1Char(' '));
            }
            if (text.size() > req.length) {
                const int dot = int(text.indexOf(QLatin1Char('.'), req.length));
                if (dot >= 0)
                    text = text.left(dot + 1);
            }
            raw = text;
        } else if (kw == QLatin1String("FAMOUS_QUOTES")) {
            raw = entries(9026, req.length);
        } else if (kw == QLatin1String("HURDLE_WORDS")) {
            raw = randomWords(9022, req.length);
        } else if (kw == QLatin1String("NUMBER_PRACTICE")) {
            raw = entries(9024, req.length);
        } else if (kw == QLatin1String("SYMBOL_TEXT")) {
            raw = entries(9028, req.length);
        } else if (kw == QLatin1String("FUN_FACTS")) {
            raw = entries(9021, req.length);
        } else if (kw == QLatin1String("BUSINESS")) {
            raw = entries(9020, req.length);
        } else if (kw == QLatin1String("MISTYPED_WORDS")) {
            raw = randomWords(9025, req.length);
        } else if (kw == QLatin1String("COMMON_WORDS")) {
            raw = ten ? numeric(req, req.length) : dictionary(req, target);
        } else if (kw == QLatin1String("PATTERN_WORDS")) {
            raw = randomWords(9063, req.length);
        } else if (kw == QLatin1String("SENTENCES")) {
            raw = ten ? numeric(req, target) : sentences(req, target);
        } else if (kw == QLatin1String("PARAGRAPHS")) {
            if (ten) {
                raw = numeric(req, target);
            } else {
                const QString known = knownKeys(0, req.knownCount);
                QString text;
                int guard = 0;
                while (text.size() < target && guard++ < 200) {
                    QString e = entries(paragraphId(), 1);
                    // Accept the text up to the first character that is not yet known.
                    for (int i = 0; i < e.size(); ++i) {
                        if (e[i] == QChar(0x1F)) {
                            ++i;
                            continue;
                        }
                        if (!isKnownChar(e[i], known)) {
                            e = e.left(i);
                            break;
                        }
                    }
                    if (e.trimmed().isEmpty())
                        continue;
                    if (!text.isEmpty())
                        text += kHardBreak;
                    text += e.trimmed();
                }
                raw = text;
            }
        } else if (kw == QLatin1String("BASIC")) {
            raw = ten ? numeric(req, target) : randomWords(9100 + req.chapter, target);
        } else if (kw == QLatin1String("PROFICIENCY_EVAL")) {
            if (ten) {
                raw = numeric(req, target);
            } else {
                QStringList pool = splitList(m_lists(9125 + req.chapter / 3));
                for (int i = int(pool.size()) - 1; i > 0; --i)
                    pool.swapItemsAt(i, m_rng.below(i + 1));
                const int count = req.ageGroup == 2 ? 3 : 2;
                const QString sep = QString(QChar(0x1F)) + QLatin1Char('A');
                raw = QStringList(pool.mid(0, count)).join(sep);
            }
        } else if (kw == QLatin1String("TRANSCRIPTION") || kw.startsWith(QLatin1String("TRANSCRIPTION:"))) {
            int n = kw.startsWith(QLatin1String("TRANSCRIPTION:")) ? kw.mid(14).toInt() + 8 : m_rng.range(9, 20);
            raw = fromWindows1252(m_lists(9041 + n));
            hiddenInfo.hidden = true;
            hiddenInfo.exercise = n - 8;
        } else if (kw == QLatin1String("DICTATION") || kw.startsWith(QLatin1String("DICTATION:"))) {
            int n = kw.startsWith(QLatin1String("DICTATION:")) ? kw.mid(10).toInt() + 20 : m_rng.range(21, 30);
            raw = fromWindows1252(m_lists(9043 + n));
            hiddenInfo.hidden = true;
            hiddenInfo.dictationLetter = n - 20;
        } else {
            raw = kw; // an unknown keyword: use it as literal text rather than nothing
        }
    }
    GeneratedText out = postProcess(raw, req.spacingTwo, req.columnLayout);
    out.hidden = hiddenInfo.hidden;
    out.exercise = hiddenInfo.exercise;
    out.dictationLetter = hiddenInfo.dictationLetter;
    return out;
}

} // namespace qe
