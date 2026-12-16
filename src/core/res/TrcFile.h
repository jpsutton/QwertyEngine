// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QVector>

#include <optional>

namespace qe {

// Object types of a TRC container (spec 01 §2.6).
enum class ResType : quint16 {
    Bitmap = 0,
    Data = 1,
    Sound = 6,
};

// One object of a container, as listed by its tables.
struct ResEntry {
    quint16 index = 0;      // index into the offset table
    quint16 type = 0;       // object type
    QString name;           // empty when the object is addressed by id
    int id = -1;            // -1 when the object is addressed by name
    bool nameReachable = true; // false for a 20-byte name without NUL (spec 01 §2.2)
    quint32 offset = 0;     // record offset, relative to dataStart
    quint32 size = 0;       // uncompressed size from the offset table
};

// A TRC resource container (`*.res`): spec 01 §2. The file is read into memory
// when opened; objects are decompressed when asked for.
class TrcFile
{
public:
    // Open and parse the tables. Returns false with *error set when the file is
    // missing or is not a well-formed container.
    bool open(const QString &path, QString *error = nullptr);

    const QString &path() const { return m_path; }
    // File name without the directory, as given on disk.
    QString fileName() const;
    const QVector<ResEntry> &entries() const { return m_entries; }

    // Lookup: the key is (type, id) or (type, name). Names are case-insensitive
    // and names longer than 19 characters never match.
    const ResEntry *find(quint16 type, int id) const;
    const ResEntry *find(quint16 type, const QString &name) const;

    // The decompressed payload of an object, or a null QByteArray with *error set
    // when the record is damaged or fails its CRC-32.
    QByteArray read(const ResEntry &entry, QString *error = nullptr) const;
    QByteArray read(quint16 type, int id, QString *error = nullptr) const;
    QByteArray read(quint16 type, const QString &name, QString *error = nullptr) const;

    // Compression method of an object's record (0 stored, 3 LZH), or -1.
    int compressionOf(const ResEntry &entry) const;

private:
    QString m_path;
    QByteArray m_file;
    quint32 m_dataStart = 0;
    QVector<ResEntry> m_entries;               // in offset-table order
    QHash<quint64, int> m_byId;                // (type << 32 | id) -> entry
    QHash<QString, QVector<int>> m_byName;     // lower-case name -> entries
};

} // namespace qe
