// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/KeyAnalysis.h"

#include "lessons/TextGen.h"

#include <algorithm>
#include <array>

namespace qe {

namespace {

// Per-key class: slot 0 lower-case letters, 1 upper-case, 2 digits, 3 punctuation.
struct KeyClass {
    int slot = -1;
    int index = 0;
};

KeyClass classify(int code, const KeyMap &map, int mode)
{
    KeyClass k;
    if (mode == 1) {
        const KeyInfo *info = map.find(code);
        if (info && code != '\r' && code != 127) {
            k.slot = 0;
            k.index = info->index;
        }
        return k;
    }
    if (code >= 'a' && code <= 'z') {
        k.slot = 0;
        k.index = code - 'a';
    } else if (code >= 'A' && code <= 'Z') {
        k.slot = 1;
        k.index = code - 'A';
    } else if (code >= '0' && code <= '9') {
        k.slot = 2;
        k.index = code - '0';
    } else if ((code >= 33 && code <= 47) || (code >= 58 && code <= 64)) {
        const KeyInfo *info = map.find(code);
        if (info) {
            k.slot = 3;
            k.index = info->index;
        }
    }
    return k;
}

struct Counters {
    std::array<std::array<int, 26>, 4> occurrences{};
    std::array<std::array<int, 26>, 4> correct{};
    std::array<std::array<qint64, 26>, 4> latencySum{};
    std::array<std::array<int, 26>, 4> shiftMistakes{}, dropped{}, transposition{}, wrongRow{}, wrongColumn{}, mirror{};
    std::array<std::array<qint64, 26>, 4> mistakeLatency{};
    std::array<std::array<int, 2>, 2> handOcc{}, handCorrect{};
    std::array<std::array<int, 9>, 2> fingerOcc{}, fingerCorrect{};
    std::array<std::array<int, 5>, 2> rowOcc{}, rowCorrect{};
};

quint16 clampU16(qint64 v)
{
    return quint16(std::clamp<qint64>(v, 0, 65535));
}

} // namespace

QVector<quint16> analyzeKeys(const KeystrokeLog &log, int mode, KeyMap::Kind keyboard)
{
    const KeyMap &map = KeyMap::get(mode == 1 ? KeyMap::Keypad : keyboard);
    Counters c;

    // Step 1: occurrences over the expected text.
    for (const QChar qc : log.expected) {
        const int code = qc.unicode();
        const KeyClass k = classify(code, map, mode);
        if (k.slot >= 0) {
            ++c.occurrences[size_t(k.slot)][size_t(k.index)];
            ++c.correct[size_t(k.slot)][size_t(k.index)];
        }
        const KeyInfo *info = map.find(code);
        if (info && code >= 32 && code < 127) {
            const int cs = info->shift ? 1 : 0;
            ++c.fingerOcc[size_t(cs)][size_t(info->finger)];
            ++c.fingerCorrect[size_t(cs)][size_t(info->finger)];
            if (mode == 0) {
                ++c.handOcc[size_t(cs)][size_t(info->hand)];
                ++c.handCorrect[size_t(cs)][size_t(info->hand)];
                ++c.rowOcc[size_t(cs)][size_t(info->row - 1)];
                ++c.rowCorrect[size_t(cs)][size_t(info->row - 1)];
            }
        }
    }

    // Step 2 and 3: alignment and classification of mistakes.
    const int n = int(log.typed.size());
    const int len = int(log.expected.size());
    int p = 0;
    bool prevCorrect = true;
    for (int i = 0; i < n; ++i) {
        const int t = log.typed[i];
        const int interval = i < log.intervals.size() ? (i == 0 ? 300 : log.intervals[i]) : 0;
        if (t != 8 && p >= 0 && p < len) {
            const KeyClass k = classify(log.expected[p].unicode(), map, mode);
            if (k.slot >= 0)
                c.latencySum[size_t(k.slot)][size_t(k.index)] += interval;
        }
        if (t == 8) {
            p = std::max(0, p - 1);
            continue;
        }
        if (p >= len)
            break;
        const int e = log.expected[p].unicode();
        if (t == e || (mode == 1 && ((t == ' ' && e == '\r') || (t == '\r' && e == ' ')))) {
            ++p;
            prevCorrect = true;
            continue;
        }
        const int nextExpected = p + 1 < len ? log.expected[p + 1].unicode() : 0;
        const int prevExpected = p > 0 ? log.expected[p - 1].unicode() : 0;
        int nextTyped = 0;
        for (int j = i + 1; j < n; ++j) {
            if (log.typed[j] != 8) {
                nextTyped = log.typed[j];
                break;
            }
        }
        const KeyClass ek = classify(e, map, mode);
        const KeyInfo *ei = map.find(e);
        const KeyInfo *ti = map.find(t);
        if (ek.slot >= 0) {
            const size_t s = size_t(ek.slot), x = size_t(ek.index);
            --c.correct[s][x];
            c.mistakeLatency[s][x] += interval;
            if (mode == 0 && ei && ti) {
                if (ei->row != ti->row && ei->col == ti->col)
                    ++c.wrongRow[s][x];
                if (ei->col != ti->col && ei->row == ti->row)
                    ++c.wrongColumn[s][x];
                if (ei->mirror != 0 && t == ei->mirror)
                    ++c.mirror[s][x];
                if (std::abs(e - t) == 32 && QChar(ushort(e)).isLetter() && QChar(ushort(t)).isLetter())
                    ++c.shiftMistakes[s][x];
            }
            if (prevCorrect && t == nextExpected)
                ++c.dropped[s][x];
            else if (prevCorrect && t == prevExpected && nextTyped == e)
                ++c.dropped[s][x]; // "doubled": added to the dropped counter in the original
            if (t == nextExpected && nextTyped == e) {
                ++c.transposition[s][x];
                const KeyClass tk = classify(t, map, mode);
                if (tk.slot >= 0)
                    ++c.transposition[size_t(tk.slot)][size_t(tk.index)];
            }
        }
        if (ei && ti && e != ' ' && t != ' ') {
            const int cs = ei->shift ? 1 : 0;
            if (mode == 0 && ei->hand != ti->hand)
                --c.handCorrect[size_t(cs)][size_t(ei->hand)];
            if (ei->finger != ti->finger)
                --c.fingerCorrect[size_t(cs)][size_t(ei->finger)];
            if (mode == 0 && ei->row != ti->row)
                --c.rowCorrect[size_t(cs)][size_t(ei->row - 1)];
        }
        if (!log.stopOnError)
            ++p;
        prevCorrect = false;
    }

    // Step 4: per-key scores into the block.
    QVector<quint16> b(kKeyBlockSize, 0);
    auto accuracy = [](int correct, int occ, bool minOne) -> int {
        if (occ <= 0)
            return 0;
        int a = correct * 100 / occ;
        if (minOne && a < 1)
            a = 1;
        return a;
    };
    for (int s = 0; s < 4; ++s) {
        for (int x = 0; x < 26; ++x) {
            const int occ = c.occurrences[size_t(s)][size_t(x)];
            if (occ <= 0)
                continue;
            const int acc = accuracy(c.correct[size_t(s)][size_t(x)], occ, true);
            qint64 lat = c.latencySum[size_t(s)][size_t(x)];
            if (lat == 0)
                lat = 1;
            const int speed = int(std::min<qint64>(255, qint64(occ) * 60000 / (lat * (mode == 1 ? 1 : 5))));
            if (mode == 1) {
                b[keyblock::LowerAccuracy + x] = quint16(acc);
                continue;
            }
            switch (s) {
            case 0:
                b[keyblock::LowerAccuracy + x] = quint16(acc);
                b[keyblock::LetterSpeed + x] = quint16(speed);
                b[keyblock::LetterScore + x] = quint16(speed * acc / 100);
                break;
            case 1:
                b[keyblock::UpperAccuracy + x] = quint16(acc);
                break;
            case 2:
                if (x < 10) {
                    b[keyblock::DigitAccuracy + x] = quint16(acc);
                    b[keyblock::DigitSpeed + x] = quint16(speed);
                }
                break;
            case 3:
                if (x < 22) {
                    b[keyblock::PunctAccuracy + x] = quint16(acc);
                    b[keyblock::PunctSpeed + x] = quint16(speed);
                }
                break;
            }
        }
    }
    for (int cs = 0; cs < 2; ++cs) {
        for (int h = 0; h < 2; ++h)
            b[keyblock::HandAccuracy + cs * 2 + h] = quint16(accuracy(c.handCorrect[size_t(cs)][size_t(h)], c.handOcc[size_t(cs)][size_t(h)], false));
        for (int f = 0; f < 9; ++f)
            b[keyblock::FingerAccuracy + cs * 9 + f] = quint16(accuracy(c.fingerCorrect[size_t(cs)][size_t(f)], c.fingerOcc[size_t(cs)][size_t(f)], true));
        for (int r = 0; r < 5; ++r)
            b[keyblock::RowAccuracy + cs * 5 + r] = quint16(accuracy(c.rowCorrect[size_t(cs)][size_t(r)], c.rowOcc[size_t(cs)][size_t(r)], true));
    }
    for (int s = 0; s < 4; ++s) {
        qint64 latSum = 0;
        qint64 transSum = 0;
        for (int x = 0; x < 26; ++x) {
            latSum += c.mistakeLatency[size_t(s)][size_t(x)];
            transSum += c.transposition[size_t(s)][size_t(x)];
        }
        for (int x = 0; x < 26; ++x) {
            const int at = s * 26 + x;
            if (latSum > 0)
                b[keyblock::MistakeLatency + at] = clampU16(c.mistakeLatency[size_t(s)][size_t(x)] * 100 / latSum);
            if (transSum > 0)
                b[keyblock::Transposition + at] = clampU16(qint64(c.transposition[size_t(s)][size_t(x)]) * 100 / transSum);
            if (mode == 0) {
                b[keyblock::ShiftMistakes + at] = clampU16(c.shiftMistakes[size_t(s)][size_t(x)]);
                b[keyblock::DroppedMistakes + at] = clampU16(c.dropped[size_t(s)][size_t(x)]);
                b[keyblock::WrongRow + at] = clampU16(c.wrongRow[size_t(s)][size_t(x)]);
                b[keyblock::WrongColumn + at] = clampU16(c.wrongColumn[size_t(s)][size_t(x)]);
                b[keyblock::MirrorImage + at] = clampU16(c.mirror[size_t(s)][size_t(x)]);
            }
        }
    }
    return b;
}

QVector<quint16> mergeBlocks(const QVector<quint16> &a, int na, const QVector<quint16> &b, int nb)
{
    QVector<quint16> out(kKeyBlockSize, 0);
    for (int i = 0; i < kKeyBlockSize; ++i) {
        const int av = i < a.size() ? a[i] : 0;
        const int bv = i < b.size() ? b[i] : 0;
        if (av == 0)
            out[i] = quint16(bv);
        else if (bv == 0)
            out[i] = quint16(av);
        else
            out[i] = quint16((av * na + bv * nb) / std::max(1, na + nb));
    }
    return out;
}

void KeyStats::add(const QVector<quint16> &analysis)
{
    last = analysis;
    session = mergeBlocks(session, sessionCount, analysis, 1);
    ++sessionCount;
    persistent = (sessionCount == persistentCount + 1) ? session : mergeBlocks(persistent, persistentCount, session, sessionCount);
    ++persistentCount;
}

QVector<quint16> KeyStats::displayed() const
{
    return mergeBlocks(persistent, persistentCount, session, sessionCount);
}

int keyAccuracy(const QVector<quint16> &block, QChar c, int mode)
{
    const KeyMap &map = KeyMap::get(mode == 1 ? KeyMap::Keypad : KeyMap::Standard);
    const KeyClass k = classify(c.unicode(), map, mode);
    if (k.slot < 0 || block.size() < kKeyBlockSize)
        return 0;
    switch (k.slot) {
    case 0: return block[keyblock::LowerAccuracy + k.index];
    case 1: return block[keyblock::UpperAccuracy + k.index];
    case 2: return block[keyblock::DigitAccuracy + k.index];
    default: return block[keyblock::PunctAccuracy + k.index];
    }
}

QString weakestLetters(const QVector<quint16> &last, const QVector<quint16> &persistent)
{
    static const int weight[26] = {781, 128, 293, 411, 1305, 288, 139, 585, 677, 23, 42, 360, 262,
                                   728, 821, 215, 14,  664,  646, 902, 277, 100, 149, 30, 151, 9};
    std::array<int, 26> product{};
    for (int i = 0; i < 26; ++i) {
        auto source = [&](const QVector<quint16> &b, bool &has) {
            if (b.size() < kKeyBlockSize || b[keyblock::LetterSpeed + i] == 0)
                return 100;
            has = true;
            return int(b[keyblock::LowerAccuracy + i]);
        };
        bool hasLast = false, hasPersistent = false;
        const int a = source(last, hasLast);
        const int b = source(persistent, hasPersistent);
        const int score = (a + b) / 2;
        product[size_t(i)] = (!hasLast && !hasPersistent) ? 0 : weight[i] * (100 - score);
    }
    QString out;
    for (int k = 0; k < 7; ++k) {
        int best = 0, bestIndex = -1;
        for (int i = 0; i < 26; ++i) {
            if (product[size_t(i)] > best) {
                best = product[size_t(i)];
                bestIndex = i;
            }
        }
        if (best <= 0)
            break;
        out += QChar('a' + bestIndex);
        product[size_t(bestIndex)] = -1;
    }
    return out;
}

int introChapter(QChar key)
{
    static const struct {
        const char *keys;
        int chapter;
    } table[] = {{"asdf", 1},        {"jkl;", 2},         {"ei", 3},    {"gh'", 4},     {"ur", 5},
                 {"ty", 6},          {"qwop", 7},         {"vbnm", 8},  {"zxc", 9},     {",.", 10},
                 {"HIJKLMNOPUY", 11}, {"ABCDEFGORSTVWXZ", 12}, {"?:\"!", 13}, {"123", 14}, {"456", 15},
                 {"78", 16},         {"90", 17},          {"@#$", 18},  {"%^", 19},     {"&*", 20},
                 {"()_-", 21},       {"+=", 22},          {"[]{}", 23}, {"<>/", 24}};
    for (const auto &row : table) {
        if (QLatin1String(row.keys).contains(key))
            return row.chapter;
    }
    return 0;
}

int remedialChapter(const QVector<quint16> &lastAnalysis, int knownCount, int currentChapter)
{
    const QString known = TextGenerator::knownKeys(0, knownCount);
    int bestAccuracy = 35;
    int bestChapter = 0;
    for (const QChar k : known) {
        if (k == QLatin1Char('Y') || k == QLatin1Char('A'))
            continue;
        const int acc = keyAccuracy(lastAnalysis, k, 0);
        const int chapter = introChapter(k);
        if (acc > 0 && acc < bestAccuracy && chapter > 0 && chapter < currentChapter) {
            bestAccuracy = acc;
            bestChapter = chapter;
        }
    }
    return bestChapter;
}

} // namespace qe
