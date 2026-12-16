// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/TrcFile.h"

#include "res/Lzh.h"

#include <QFile>
#include <QFileInfo>

namespace qe {

namespace {

constexpr qsizetype kHeaderSize = 0x50;
constexpr qsizetype kRecordHeader = 18;

quint16 u16(const QByteArray &b, qsizetype off)
{
    const auto *p = reinterpret_cast<const quint8 *>(b.constData()) + off;
    return quint16(p[0] | (p[1] << 8));
}

quint32 u32(const QByteArray &b, qsizetype off)
{
    const auto *p = reinterpret_cast<const quint8 *>(b.constData()) + off;
    return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24);
}

quint64 idKey(quint16 type, int id)
{
    return (quint64(type) << 32) | quint32(id);
}

} // namespace

bool TrcFile::open(const QString &path, QString *error)
{
    auto fail = [&](const QString &why) {
        if (error)
            *error = QStringLiteral("%1: %2").arg(path, why);
        return false;
    };

    *this = TrcFile();
    m_path = path;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return fail(f.errorString());
    m_file = f.readAll();

    if (m_file.size() < kHeaderSize || !m_file.startsWith("TRC0.0.1"))
        return fail(QStringLiteral("not a TRC container"));

    const quint16 count = u16(m_file, 0x38);
    const quint32 nameOff = u32(m_file, 0x3A);
    const quint16 nameSize = u16(m_file, 0x3E);
    const quint32 idOff = u32(m_file, 0x40);
    const quint16 idSize = u16(m_file, 0x44);
    const quint32 offOff = u32(m_file, 0x46);
    const quint16 offSize = u16(m_file, 0x4A);
    m_dataStart = u32(m_file, 0x4C);

    auto inFile = [&](quint32 off, quint32 size) { return quint64(off) + size <= quint64(m_file.size()); };
    if (!inFile(nameOff, nameSize) || !inFile(idOff, idSize) || !inFile(offOff, offSize))
        return fail(QStringLiteral("table lies outside the file"));
    if (offSize != quint32(count) * 8)
        return fail(QStringLiteral("offset table size does not match the object count"));

    m_entries.resize(count);
    for (quint16 i = 0; i < count; ++i) {
        ResEntry &e = m_entries[i];
        e.index = i;
        e.offset = u32(m_file, offOff + i * 8);
        e.size = u32(m_file, offOff + i * 8 + 4);
        e.type = 0xFFFF;
    }

    // Name table: 24-byte entries.
    for (quint32 pos = 0; pos + 24 <= nameSize; pos += 24) {
        const char *raw = m_file.constData() + nameOff + pos;
        int len = 0;
        while (len < 20 && raw[len] != '\0')
            ++len;
        const quint16 index = u16(m_file, nameOff + pos + 20);
        const quint16 type = u16(m_file, nameOff + pos + 22);
        if (index >= count)
            return fail(QStringLiteral("name table refers to object %1 of %2").arg(index).arg(count));
        ResEntry &e = m_entries[index];
        e.name = QString::fromLatin1(raw, len);
        e.type = type;
        e.nameReachable = len < 20;
    }

    // Id table: 6-byte entries.
    for (quint32 pos = 0; pos + 6 <= idSize; pos += 6) {
        const quint16 id = u16(m_file, idOff + pos);
        const quint16 index = u16(m_file, idOff + pos + 2);
        const quint16 type = u16(m_file, idOff + pos + 4);
        if (index >= count)
            return fail(QStringLiteral("id table refers to object %1 of %2").arg(index).arg(count));
        ResEntry &e = m_entries[index];
        e.id = id;
        e.type = type;
    }

    for (const ResEntry &e : std::as_const(m_entries)) {
        if (e.id >= 0)
            m_byId.insert(idKey(e.type, e.id), e.index);
        if (!e.name.isEmpty() && e.nameReachable)
            m_byName[e.name.toLower()].append(e.index);
    }
    return true;
}

QString TrcFile::fileName() const
{
    return QFileInfo(m_path).fileName();
}

const ResEntry *TrcFile::find(quint16 type, int id) const
{
    const auto it = m_byId.constFind(idKey(type, id));
    return it == m_byId.constEnd() ? nullptr : &m_entries[it.value()];
}

const ResEntry *TrcFile::find(quint16 type, const QString &name) const
{
    if (name.size() > 19)
        return nullptr;
    const auto it = m_byName.constFind(name.toLower());
    if (it == m_byName.constEnd())
        return nullptr;
    for (const int index : it.value()) {
        if (m_entries[index].type == type)
            return &m_entries[index];
    }
    return nullptr;
}

int TrcFile::compressionOf(const ResEntry &entry) const
{
    const quint64 at = quint64(m_dataStart) + entry.offset;
    if (at + kRecordHeader > quint64(m_file.size()))
        return -1;
    return u16(m_file, qsizetype(at) + 4);
}

QByteArray TrcFile::read(const ResEntry &entry, QString *error) const
{
    auto reject = [&](const QString &why) {
        if (error)
            *error = QStringLiteral("%1 object %2: %3").arg(fileName()).arg(entry.index).arg(why);
        return QByteArray();
    };

    const quint64 at = quint64(m_dataStart) + entry.offset;
    if (at + kRecordHeader > quint64(m_file.size()))
        return reject(QStringLiteral("record lies outside the file"));
    const qsizetype rec = qsizetype(at);
    if (m_file[rec] != 'T' || m_file[rec + 1] != 'Z')
        return reject(QStringLiteral("no TZ record signature"));
    const quint16 method = u16(m_file, rec + 4);
    const quint32 size = u32(m_file, rec + 6);
    const quint32 total = u32(m_file, rec + 10);
    if (total < quint32(kRecordHeader) || at + total > quint64(m_file.size()))
        return reject(QStringLiteral("record size is wrong"));
    const QByteArrayView payload = QByteArrayView(m_file).sliced(rec + kRecordHeader, qsizetype(total) - kRecordHeader);

    if (method == 0) {
        if (quint32(payload.size()) < size)
            return reject(QStringLiteral("stored object is shorter than its size"));
        return payload.first(size).toByteArray();
    }
    if (method == 3) {
        QString why;
        QByteArray out = lzhDecompress(payload, size, &why);
        if (out.isNull())
            return reject(why);
        return out;
    }
    return reject(QStringLiteral("compression method %1 is not supported").arg(method));
}

QByteArray TrcFile::read(quint16 type, int id, QString *error) const
{
    const ResEntry *e = find(type, id);
    if (!e) {
        if (error)
            *error = QStringLiteral("%1: no object of type %2 with id %3").arg(fileName()).arg(type).arg(id);
        return QByteArray();
    }
    return read(*e, error);
}

QByteArray TrcFile::read(quint16 type, const QString &name, QString *error) const
{
    const ResEntry *e = find(type, name);
    if (!e) {
        if (error)
            *error = QStringLiteral("%1: no object of type %2 named %3").arg(fileName()).arg(type).arg(name);
        return QByteArray();
    }
    return read(*e, error);
}

} // namespace qe
