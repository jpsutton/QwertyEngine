// SPDX-License-Identifier: GPL-3.0-or-later
#include "users/Archive.h"

namespace qe {

namespace {

// Code points of 0x80..0x9F in Windows-1252 (0 = undefined, kept as the control code).
constexpr char16_t kHigh[32] = {0x20AC, 0,      0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
                                0x2039, 0x0152, 0,      0x017D, 0,      0,      0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
                                0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0,      0x017E, 0x0178};

} // namespace

QString fromWindows1252(const QByteArray &bytes)
{
    QString s;
    s.reserve(bytes.size());
    for (const char c : bytes) {
        const uchar u = uchar(c);
        if (u >= 0x80 && u <= 0x9F && kHigh[u - 0x80] != 0)
            s.append(QChar(kHigh[u - 0x80]));
        else
            s.append(QChar(u));
    }
    return s;
}

QByteArray toWindows1252(const QString &s)
{
    QByteArray out;
    out.reserve(s.size());
    for (const QChar c : s) {
        const char16_t u = c.unicode();
        if (u < 0x80 || (u >= 0xA0 && u <= 0xFF)) {
            out.append(char(u));
            continue;
        }
        bool found = false;
        for (int i = 0; i < 32; ++i) {
            if (kHigh[i] == u) {
                out.append(char(0x80 + i));
                found = true;
                break;
            }
        }
        if (!found)
            out.append('?');
    }
    return out;
}

// ------------------------------------------------------------------ reader

bool ArchiveReader::need(int n)
{
    if (!m_ok || m_pos + n > m_data.size()) {
        m_ok = false;
        return false;
    }
    return true;
}

quint8 ArchiveReader::u8()
{
    if (!need(1))
        return 0;
    return quint8(m_data[m_pos++]);
}

quint16 ArchiveReader::u16()
{
    if (!need(2))
        return 0;
    const quint16 v = quint16(quint8(m_data[m_pos]) | (quint8(m_data[m_pos + 1]) << 8));
    m_pos += 2;
    return v;
}

quint32 ArchiveReader::u32()
{
    const quint32 lo = u16();
    const quint32 hi = u16();
    return lo | (hi << 16);
}

QByteArray ArchiveReader::raw(int n)
{
    if (n < 0 || !need(n))
        return QByteArray(n > 0 ? n : 0, '\0');
    const QByteArray b = m_data.mid(m_pos, n);
    m_pos += n;
    return b;
}

QString ArchiveReader::str()
{
    quint32 len = u8();
    bool wide = false;
    if (len == 0xFF) {
        len = u16();
        if (len == 0xFFFE) { // Unicode marker: the length follows in the same scheme
            wide = true;
            len = u8();
            if (len == 0xFF) {
                len = u16();
                if (len == 0xFFFF)
                    len = u32();
            }
        } else if (len == 0xFFFF) {
            len = u32();
        }
    }
    if (wide) {
        const QByteArray b = raw(int(len) * 2);
        return QString::fromUtf16(reinterpret_cast<const char16_t *>(b.constData()), qsizetype(len));
    }
    return fromWindows1252(raw(int(len)));
}

quint32 ArchiveReader::count()
{
    const quint32 n = u16();
    return n == 0xFFFF ? u32() : n;
}

QStringList ArchiveReader::stringArray()
{
    QStringList l;
    const quint32 n = count();
    for (quint32 i = 0; i < n && m_ok; ++i)
        l.append(str());
    return l;
}

QString ArchiveReader::objectClass()
{
    const quint16 tag = u16();
    if (!m_ok || tag == 0)
        return QString();
    if (tag == 0xFFFF) { // new class description: schema, name
        u16();
        const quint16 len = u16();
        const QString name = QString::fromLatin1(raw(len));
        m_classes.insert(m_nextIndex++, name);
        ++m_nextIndex; // the object itself
        return name;
    }
    if (tag & 0x8000) { // object of an already described class
        const quint32 index = tag & 0x7FFF;
        ++m_nextIndex;
        return m_classes.value(index);
    }
    m_ok = false; // a back-reference to an earlier object: never written by the original
    return QString();
}

// ------------------------------------------------------------------ writer

void ArchiveWriter::u16(quint16 v)
{
    m_out.append(char(v & 0xFF));
    m_out.append(char(v >> 8));
}

void ArchiveWriter::u32(quint32 v)
{
    u16(quint16(v & 0xFFFF));
    u16(quint16(v >> 16));
}

void ArchiveWriter::str(const QString &s)
{
    const QByteArray b = toWindows1252(s);
    const qsizetype len = b.size();
    if (len < 255) {
        u8(quint8(len));
    } else if (len < 0xFFFE) {
        u8(0xFF);
        u16(quint16(len));
    } else {
        u8(0xFF);
        u16(0xFFFF);
        u32(quint32(len));
    }
    m_out.append(b);
}

void ArchiveWriter::count(quint32 n)
{
    if (n < 0xFFFF) {
        u16(quint16(n));
    } else {
        u16(0xFFFF);
        u32(n);
    }
}

void ArchiveWriter::stringArray(const QStringList &l)
{
    count(quint32(l.size()));
    for (const QString &s : l)
        str(s);
}

void ArchiveWriter::objectHeader(const QString &className, quint16 schema)
{
    const auto it = m_classes.constFind(className);
    if (it != m_classes.constEnd()) {
        u16(quint16(0x8000 | it.value()));
        ++m_nextIndex; // the object
        return;
    }
    u16(0xFFFF);
    u16(schema);
    const QByteArray name = className.toLatin1();
    u16(quint16(name.size()));
    m_out.append(name);
    m_classes.insert(className, m_nextIndex++);
    ++m_nextIndex; // the object
}

} // namespace qe
