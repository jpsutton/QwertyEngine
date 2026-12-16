// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/Curriculum.h"

#include "users/Archive.h"

namespace qe {

namespace {

class RecordReader
{
public:
    explicit RecordReader(const QByteArray &d) : m_d(d) {}
    bool ok() const { return m_ok; }
    quint32 u32()
    {
        if (m_pos + 4 > m_d.size()) {
            m_ok = false;
            return 0;
        }
        const auto *p = reinterpret_cast<const uchar *>(m_d.constData()) + m_pos;
        m_pos += 4;
        return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24);
    }
    QString str()
    {
        const quint32 len = u32();
        if (len >= 0xFFFF)
            return QString(); // treated as an empty string
        if (m_pos + qsizetype(len) > m_d.size()) {
            m_ok = false;
            return QString();
        }
        const QString s = fromWindows1252(m_d.mid(m_pos, qsizetype(len)));
        m_pos += qsizetype(len);
        return s;
    }

private:
    const QByteArray &m_d;
    qsizetype m_pos = 0;
    bool m_ok = true;
};

} // namespace

int CurriculumRecord::windowType() const
{
    static const QHash<QString, int> types = {
        {QStringLiteral("LL_INTRO"), 0},   {QStringLiteral("LL_DRILL"), 1},    {QStringLiteral("LL_PROF"), 2},
        {QStringLiteral("LL_LAPTOP"), 3},  {QStringLiteral("LL_CHAMELEON"), 4}, {QStringLiteral("LL_FLY"), 5},
        {QStringLiteral("LL_RACE"), 6},    {QStringLiteral("LL_SUB"), 7},       {QStringLiteral("LL_GROC"), 8},
        {QStringLiteral("LL_SPACE"), 9},   {QStringLiteral("LL_PENGUIN"), 12},
    };
    return types.value(lessonType, 3);
}

CurriculumRecord parseCurriculumRecord(const QByteArray &data, int id)
{
    CurriculumRecord r;
    RecordReader in(data);
    r.id = id;
    r.chapter = in.u32();
    r.sub = in.u32();
    r.title = in.str();
    r.mavisIntro = in.str();
    r.text = in.str();
    r.textIsSource = in.u32() == 1;
    r.isQuiz = in.u32() == 1;
    r.quizNumber = in.u32();
    in.u32(); // reserved
    r.isIntro = in.u32() == 1;
    r.length = in.u32();
    r.lessonType = in.str();
    r.keys = in.str();
    r.normalFlag = in.u32() == 1;
    r.tier = in.u32();
    r.voiceCode = in.str();
    r.valid = in.ok();
    return r;
}

void Curriculum::load(const Provider &provider)
{
    m_records.clear();
    auto add = [&](int first, int last) {
        for (int id = first; id <= last; ++id) {
            const QByteArray raw = provider(id);
            if (raw.isEmpty())
                continue;
            const CurriculumRecord r = parseCurriculumRecord(raw, id);
            if (r.valid)
                m_records.insert(id, r);
        }
    };
    add(6000, 6224);
    add(8000, 8067);
    add(8500, 8501);
    add(8600, 8602);
    add(8700, 8702);
}

int Curriculum::baseId(int mode, int chapter)
{
    static const int typing[26] = {6000, 6001, 6007, 6015, 6023, 6029, 6036, 6044, 6051, 6059, 6066, 6075, 6081,
                                   6090, 6099, 6105, 6114, 6120, 6128, 6135, 6143, 6149, 6159, 6166, 6172, 6183};
    static const int tenKey[7] = {8000, 8001, 8007, 8015, 8024, 8032, 8048};
    if (mode == 0)
        return chapter >= 0 && chapter < 26 ? typing[chapter] : -1;
    return chapter >= 0 && chapter < 7 ? tenKey[chapter] : -1;
}

const CurriculumRecord &Curriculum::record(int mode, int chapter, int sub) const
{
    const int base = baseId(mode, chapter);
    return base < 0 ? m_none : byId(base + sub);
}

const CurriculumRecord &Curriculum::byId(int id) const
{
    const auto it = m_records.constFind(id);
    return it == m_records.constEnd() ? m_none : it.value();
}

int Curriculum::lessonCount(int mode, int chapter) const
{
    // Chapter base ids are contiguous, so stop where the records' chapter changes.
    const quint32 stored = quint32(mode == 1 ? 100 + chapter : chapter);
    int n = 0;
    for (;;) {
        const CurriculumRecord &r = record(mode, chapter, n);
        if (!r.valid || r.chapter != stored)
            break;
        ++n;
    }
    return n;
}

QStringList splitList(const QByteArray &data)
{
    QByteArray d = data;
    while (!d.isEmpty() && (d.endsWith('\0') || d.endsWith('\x07')))
        d.chop(1);
    QStringList out;
    for (const QByteArray &part : d.split('\x07'))
        out.append(fromWindows1252(part));
    return out;
}

} // namespace qe
