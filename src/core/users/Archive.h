// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

namespace qe {

// The binary object-archive format of the original's persistent files: the
// serialization of the Microsoft Foundation Classes (32-bit, ANSI), as described in
// spec 05 §1. Little-endian integers, length-prefixed Windows-1252 strings, and
// objects tagged with their class.

class ArchiveReader
{
public:
    explicit ArchiveReader(const QByteArray &data) : m_data(data) {}

    bool ok() const { return m_ok; }
    bool atEnd() const { return m_pos >= m_data.size(); }
    qsizetype position() const { return m_pos; }

    quint8 u8();
    quint16 u16();
    quint32 u32();
    QByteArray raw(int n);
    // A string: u8 length, or 0xFF + u16, or 0xFF 0xFFFF + u32; the Unicode marker
    // form (0xFF 0xFFFE) is accepted too.
    QString str();
    // An element count: u16, or 0xFFFF followed by u32.
    quint32 count();
    QStringList stringArray();

    // Read an object tag. Returns the object's class name: for a new class header
    // the name that follows, for a reference to a known class the name it stands
    // for. An empty string means a null object (or an error, see ok()).
    QString objectClass();

private:
    bool need(int n);

    QByteArray m_data;
    qsizetype m_pos = 0;
    bool m_ok = true;
    QHash<quint32, QString> m_classes; // index -> class name
    quint32 m_nextIndex = 1;
};

class ArchiveWriter
{
public:
    void u8(quint8 v) { m_out.append(char(v)); }
    void u16(quint16 v);
    void u32(quint32 v);
    void raw(const QByteArray &b) { m_out.append(b); }
    void str(const QString &s);
    void count(quint32 n);
    void stringArray(const QStringList &l);
    // The tag in front of an object of `className` (schema as the original wrote it).
    void objectHeader(const QString &className, quint16 schema);

    const QByteArray &data() const { return m_out; }

private:
    QByteArray m_out;
    QHash<QString, quint32> m_classes;
    quint32 m_nextIndex = 1;
};

// Windows-1252 <-> QString.
QString fromWindows1252(const QByteArray &bytes);
QByteArray toWindows1252(const QString &s);

} // namespace qe
