// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/IsoImage.h"

namespace qe {

namespace {

constexpr int kLogicalBlock = 2048;

quint32 le32(const uchar *p) { return quint32(p[0]) | quint32(p[1]) << 8 | quint32(p[2]) << 16 | quint32(p[3]) << 24; }

// The Rock Ridge alternate name ("NM" entries) of a directory record, empty when it has none.
QString rockRidgeName(const uchar *rec, int recLen, int nameLen)
{
    int pos = 33 + nameLen;
    if (nameLen % 2 == 0)
        ++pos; // padding byte after an even-length name
    QByteArray name;
    while (pos + 4 <= recLen) {
        const int len = rec[pos + 2];
        if (len < 4 || pos + len > recLen)
            break;
        if (rec[pos] == 'N' && rec[pos + 1] == 'M' && len > 5) {
            const int flags = rec[pos + 4];
            if (!(flags & 0x6)) // not "." or ".."
                name.append(reinterpret_cast<const char *>(rec + pos + 5), len - 5);
        }
        pos += len;
    }
    return QString::fromUtf8(name);
}

QString cleanName(QString name)
{
    const int semi = name.lastIndexOf(QLatin1Char(';'));
    if (semi > 0)
        name.truncate(semi);
    if (name.endsWith(QLatin1Char('.')) && name.size() > 1)
        name.chop(1);
    return name;
}

} // namespace

bool IsoImage::open(const QString &fileName, QString *error)
{
    m_file.close();
    m_entries.clear();
    m_error.clear();
    auto fail = [&](const QString &msg) {
        if (error)
            *error = msg;
        m_file.close();
        m_entries.clear();
        return false;
    };
    m_file.setFileName(fileName);
    if (!m_file.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("The disc image cannot be opened: %1").arg(m_file.errorString()));
    if (!detectLayout())
        return fail(QStringLiteral("This is not an ISO 9660 disc image."));

    // The volume descriptors start at block 16; a Joliet supplementary descriptor wins over the
    // primary one because it carries the long, mixed-case names.
    quint32 primaryRoot = 0, primaryLength = 0, jolietRoot = 0, jolietLength = 0;
    for (quint32 b = 16; b < 16 + 64; ++b) {
        QByteArray d;
        if (!readBlocks(b, 1, &d))
            break;
        const uchar *p = reinterpret_cast<const uchar *>(d.constData());
        if (memcmp(p + 1, "CD001", 5) != 0)
            break;
        const int type = p[0];
        if (type == 255)
            break;
        if (type == 1 && primaryRoot == 0) {
            primaryRoot = le32(p + 156 + 2);
            primaryLength = le32(p + 156 + 10);
        } else if (type == 2) {
            const uchar *esc = p + 88;
            const bool joliet = esc[0] == '%' && esc[1] == '/' && (esc[2] == '@' || esc[2] == 'C' || esc[2] == 'E');
            if (joliet && jolietRoot == 0) {
                jolietRoot = le32(p + 156 + 2);
                jolietLength = le32(p + 156 + 10);
            }
        }
    }
    if (jolietRoot) {
        if (!readDirectory(QString(), jolietRoot, jolietLength, true, 0))
            return fail(m_error.isEmpty() ? QStringLiteral("The disc image's directory is damaged.") : m_error);
    } else if (primaryRoot) {
        if (!readDirectory(QString(), primaryRoot, primaryLength, false, 0))
            return fail(m_error.isEmpty() ? QStringLiteral("The disc image's directory is damaged.") : m_error);
    } else {
        return fail(QStringLiteral("This is not an ISO 9660 disc image."));
    }
    return true;
}

// Find the sector framing from where the "CD001" signature of block 16 sits.
bool IsoImage::detectLayout()
{
    struct Layout {
        int sector, offset;
    };
    for (const Layout l : {Layout{2048, 0}, Layout{2352, 16}, Layout{2352, 24}}) {
        if (!m_file.seek(qint64(16) * l.sector + l.offset))
            continue;
        const QByteArray sig = m_file.read(6);
        if (sig.size() == 6 && sig.mid(1) == "CD001" && (sig[0] == 1 || sig[0] == 2)) {
            m_sectorSize = l.sector;
            m_dataOffset = l.offset;
            return true;
        }
    }
    return false;
}

bool IsoImage::readBlocks(quint32 block, quint32 count, QByteArray *out)
{
    out->clear();
    if (m_sectorSize == 2048) {
        if (!m_file.seek(qint64(block) * 2048))
            return false;
        *out = m_file.read(qint64(count) * 2048);
        return out->size() == qint64(count) * 2048;
    }
    for (quint32 i = 0; i < count; ++i) {
        if (!m_file.seek(qint64(block + i) * m_sectorSize + m_dataOffset))
            return false;
        const QByteArray s = m_file.read(kLogicalBlock);
        if (s.size() != kLogicalBlock)
            return false;
        out->append(s);
    }
    return true;
}

bool IsoImage::readDirectory(const QString &parent, quint32 block, quint32 length, bool joliet, int depth)
{
    if (depth > 32) {
        m_error = QStringLiteral("The disc image's folders are nested too deeply.");
        return false;
    }
    QByteArray dir;
    const quint32 blocks = (length + kLogicalBlock - 1) / kLogicalBlock;
    if (blocks == 0 || blocks > 4096 || !readBlocks(block, blocks, &dir))
        return false;
    const uchar *d = reinterpret_cast<const uchar *>(dir.constData());
    struct Pending {
        QString path;
        quint32 block, length;
    };
    QList<Pending> subdirs;
    // A file split in several extents (multi-extent flag) continues in the following records.
    int multiIndex = -1;
    quint32 pos = 0;
    while (pos < length) {
        const int recLen = d[pos];
        if (recLen == 0) { // the rest of this block is padding
            pos = (pos / kLogicalBlock + 1) * kLogicalBlock;
            continue;
        }
        if (recLen < 34 || pos + recLen > quint32(dir.size()))
            return false;
        const uchar *rec = d + pos;
        const int nameLen = rec[32];
        if (33 + nameLen > recLen)
            return false;
        const quint32 extent = le32(rec + 2), size = le32(rec + 10);
        const int flags = rec[25];
        pos += recLen;
        if (nameLen == 1 && (rec[33] == 0 || rec[33] == 1))
            continue;
        QString name;
        if (joliet) {
            for (int i = 0; i + 1 < nameLen; i += 2)
                name += QChar(ushort(rec[33 + i] << 8 | rec[34 + i]));
        } else {
            name = rockRidgeName(rec, recLen, nameLen);
            if (name.isEmpty())
                name = QString::fromLatin1(reinterpret_cast<const char *>(rec + 33), nameLen);
        }
        name = cleanName(name);
        if (name.isEmpty())
            continue;
        const QString path = parent + QLatin1Char('/') + name;
        if (flags & 0x02) {
            Entry e;
            e.path = path;
            e.isDir = true;
            m_entries.append(e);
            subdirs.append({path, extent, size});
            multiIndex = -1;
            continue;
        }
        if (multiIndex >= 0 && m_entries[multiIndex].path == path) {
            m_entries[multiIndex].extents.append({extent, size});
            m_entries[multiIndex].size += size;
            if (!(flags & 0x80))
                multiIndex = -1;
            continue;
        }
        Entry e;
        e.path = path;
        e.size = size;
        e.extents.append({extent, size});
        m_entries.append(e);
        multiIndex = (flags & 0x80) ? int(m_entries.size()) - 1 : -1;
    }
    for (const Pending &s : std::as_const(subdirs)) {
        if (!readDirectory(s.path, s.block, s.length, joliet, depth + 1))
            return false;
    }
    return true;
}

bool IsoImage::copyTo(const Entry &entry, QIODevice &out, QString *error, const std::function<bool(quint64)> &progress)
{
    auto fail = [&](const QString &msg) {
        if (error)
            *error = msg;
        return false;
    };
    quint64 done = 0;
    constexpr quint32 kChunkBlocks = 512; // 1 MiB
    for (const Extent &x : entry.extents) {
        quint64 left = x.length;
        quint32 block = x.block;
        while (left > 0) {
            const quint32 blocks = qMin<quint64>(kChunkBlocks, (left + kLogicalBlock - 1) / kLogicalBlock);
            QByteArray data;
            if (!readBlocks(block, blocks, &data))
                return fail(QStringLiteral("The disc image is cut short (%1).").arg(entry.path));
            const qint64 take = qint64(qMin<quint64>(left, quint64(data.size())));
            if (out.write(data.constData(), take) != take)
                return fail(QStringLiteral("Writing %1 failed: %2").arg(entry.path, out.errorString()));
            left -= quint64(take);
            block += blocks;
            done += quint64(take);
            if (progress && !progress(done)) {
                if (error)
                    error->clear();
                return false;
            }
        }
    }
    return true;
}

} // namespace qe
