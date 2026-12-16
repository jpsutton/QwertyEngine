// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QFile>
#include <QList>
#include <QString>

#include <functional>

namespace qe {

// A reader for ISO 9660 disc images (the standard ECMA-119 format, with the Joliet
// and Rock Ridge name extensions). It lists the files of the image and copies them
// out; it knows nothing about what the files are. Images in 2048-byte sectors
// (.iso) and raw 2352-byte sectors (.bin, mode 1 and mode 2 form 1) are read.
class IsoImage
{
public:
    struct Extent {
        quint32 block = 0;
        quint32 length = 0;
    };
    struct Entry {
        QString path;                // "/Run/mavis.res": '/' separators, no version suffix
        bool isDir = false;
        quint64 size = 0;
        QList<Extent> extents;       // a file larger than 4 GiB has several
    };

    bool open(const QString &fileName, QString *error = nullptr);
    bool isOpen() const { return m_file.isOpen(); }
    // Every file and directory, parents before children.
    const QList<Entry> &entries() const { return m_entries; }

    // Copy the file's bytes to `out`. `progress` is called with the bytes copied so far
    // and returns false to cancel (the copy then fails with an empty error).
    bool copyTo(const Entry &entry, QIODevice &out, QString *error = nullptr,
                const std::function<bool(quint64)> &progress = {});

private:
    bool detectLayout();
    bool readBlocks(quint32 block, quint32 count, QByteArray *out);
    bool readDirectory(const QString &parent, quint32 block, quint32 length, bool joliet, int depth);

    QFile m_file;
    int m_sectorSize = 2048;
    int m_dataOffset = 0;
    QList<Entry> m_entries;
    QString m_error;
};

} // namespace qe
