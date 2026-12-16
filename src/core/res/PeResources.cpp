// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/PeResources.h"

#include <QFile>

#include <algorithm>

namespace qe {

namespace {

quint16 u16(const QByteArray &b, qsizetype off)
{
    const auto *p = reinterpret_cast<const uchar *>(b.constData()) + off;
    return quint16(p[0] | (p[1] << 8));
}

quint32 u32(const QByteArray &b, qsizetype off)
{
    const auto *p = reinterpret_cast<const uchar *>(b.constData()) + off;
    return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24);
}

quint64 key(quint32 type, quint32 id)
{
    return (quint64(type) << 32) | id;
}

} // namespace

bool PeResources::load(const QString &path, QString *error)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("%1: %2").arg(path, f.errorString());
        return false;
    }
    return parse(f.readAll(), error);
}

qsizetype PeResources::rvaToOffset(quint32 rva) const
{
    for (const Section &s : m_sections) {
        const quint32 span = std::max(s.virtualSize, s.rawSize);
        if (rva >= s.rva && rva < s.rva + span)
            return qsizetype(s.rawPointer) + qsizetype(rva - s.rva);
    }
    return -1;
}

bool PeResources::parse(const QByteArray &exe, QString *error)
{
    auto fail = [&](const QString &why) {
        if (error)
            *error = why;
        return false;
    };
    m_items.clear();
    m_strings.clear();
    m_sections.clear();
    m_exe = exe;

    if (exe.size() < 0x40 || exe[0] != 'M' || exe[1] != 'Z')
        return fail(QStringLiteral("not a PE executable"));
    const qsizetype pe = qsizetype(u32(exe, 0x3C));
    if (pe + 24 > exe.size() || exe.mid(pe, 4) != QByteArray("PE\0\0", 4))
        return fail(QStringLiteral("no PE signature"));
    const int sectionCount = u16(exe, pe + 6);
    const int optionalSize = u16(exe, pe + 20);
    const qsizetype opt = pe + 24;
    if (opt + optionalSize > exe.size())
        return fail(QStringLiteral("PE header is cut short"));
    const quint16 magic = u16(exe, opt);
    const qsizetype directories = opt + (magic == 0x20B ? 112 : 96);
    if (directories + 24 > opt + optionalSize)
        return fail(QStringLiteral("PE has no resource directory entry"));
    const quint32 resourceRva = u32(exe, directories + 2 * 8);
    const quint32 resourceSize = u32(exe, directories + 2 * 8 + 4);

    const qsizetype sections = opt + optionalSize;
    if (sections + qsizetype(sectionCount) * 40 > exe.size())
        return fail(QStringLiteral("PE section table is cut short"));
    for (int i = 0; i < sectionCount; ++i) {
        const qsizetype s = sections + i * 40;
        m_sections.append({u32(exe, s + 12), u32(exe, s + 8), u32(exe, s + 20), u32(exe, s + 16)});
    }
    if (resourceRva == 0 || resourceSize == 0)
        return fail(QStringLiteral("the executable has no resources"));
    if (!walk(exe, resourceRva, resourceRva + resourceSize, error))
        return false;

    // STRINGTABLE: type 6, block id B holds strings 16*(B-1) ... +15.
    for (const quint32 block : ids(String)) {
        const QByteArray data = resource(String, block);
        qsizetype at = 0;
        for (int i = 0; i < 16; ++i) {
            if (at + 2 > data.size())
                break;
            const int len = u16(data, at);
            at += 2;
            if (at + len * 2 > data.size())
                break;
            if (len > 0) {
                const QString s = QString::fromUtf16(reinterpret_cast<const char16_t *>(data.constData() + at), len);
                m_strings.insert(int(16 * (block - 1) + quint32(i)), s);
            }
            at += len * 2;
        }
    }
    return true;
}

bool PeResources::walk(const QByteArray &exe, quint32 base, quint32 end, QString *error)
{
    const qsizetype baseOffset = rvaToOffset(base);
    if (baseOffset < 0 || baseOffset + 16 > exe.size()) {
        if (error)
            *error = QStringLiteral("resource directory lies outside the file");
        return false;
    }
    (void)end;

    auto directory = [&](quint32 offset, auto &&visit) {
        const qsizetype at = baseOffset + qsizetype(offset);
        if (at + 16 > exe.size())
            return;
        const int count = u16(exe, at + 12) + u16(exe, at + 14);
        for (int i = 0; i < count && at + 16 + (i + 1) * 8 <= exe.size(); ++i) {
            const quint32 name = u32(exe, at + 16 + i * 8);
            const quint32 target = u32(exe, at + 16 + i * 8 + 4);
            visit(name, target);
        }
    };

    directory(0, [&](quint32 type, quint32 typeTarget) {
        if (type & 0x80000000u || !(typeTarget & 0x80000000u))
            return; // named types are not used
        directory(typeTarget & 0x7FFFFFFFu, [&](quint32 id, quint32 idTarget) {
            if (id & 0x80000000u || !(idTarget & 0x80000000u))
                return;
            bool first = true;
            directory(idTarget & 0x7FFFFFFFu, [&](quint32, quint32 dataTarget) {
                if (!first || (dataTarget & 0x80000000u))
                    return;
                first = false;
                const qsizetype entry = baseOffset + qsizetype(dataTarget);
                if (entry + 16 > exe.size())
                    return;
                m_items.insert(key(type, id), {u32(exe, entry), u32(exe, entry + 4)});
            });
        });
    });
    return true;
}

QByteArray PeResources::resource(quint32 type, quint32 id) const
{
    const auto it = m_items.constFind(key(type, id));
    if (it == m_items.constEnd())
        return QByteArray();
    const qsizetype off = rvaToOffset(it->rva);
    if (off < 0 || off + qsizetype(it->size) > m_exe.size())
        return QByteArray();
    return m_exe.mid(off, qsizetype(it->size));
}

QString PeResources::findString(const QByteArray &prefix) const
{
    // The text starts right after a NUL (or the start of the data).
    qsizetype at = 0;
    while ((at = m_exe.indexOf(prefix, at)) >= 0) {
        if (at == 0 || m_exe[at - 1] == '\0') {
            const qsizetype end = m_exe.indexOf('\0', at);
            return QString::fromLatin1(m_exe.mid(at, end < 0 ? -1 : end - at));
        }
        ++at;
    }
    return QString();
}

QList<quint32> PeResources::ids(quint32 type) const
{
    QList<quint32> out;
    for (auto it = m_items.constBegin(); it != m_items.constEnd(); ++it) {
        if (quint32(it.key() >> 32) == type)
            out.append(quint32(it.key() & 0xFFFFFFFFu));
    }
    std::sort(out.begin(), out.end());
    return out;
}

} // namespace qe
