// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>

namespace qe {

// Resource directory of a Windows PE executable: enough to read the STRINGTABLE,
// DIALOG templates and cursor from the user's copy of `Mavis10.exe` (spec 02 §6).
class PeResources
{
public:
    // Standard resource types.
    enum : quint32 { Cursor = 1, Bitmap = 2, Icon = 3, Menu = 4, Dialog = 5, String = 6, GroupCursor = 12 };

    bool load(const QString &path, QString *error = nullptr);
    // Parse an executable already in memory (used by tests).
    bool parse(const QByteArray &exe, QString *error = nullptr);

    // The data of resource (type, id); empty when it does not exist. When the
    // resource exists in several languages the first one listed is returned.
    QByteArray resource(quint32 type, quint32 id) const;
    QList<quint32> ids(quint32 type) const;

    // Every string of the STRINGTABLE by its string id: block B holds the strings
    // 16*(B-1) ... 16*(B-1)+15, each a u16 length followed by UTF-16LE characters.
    const QHash<int, QString> &strings() const { return m_strings; }
    // A NUL-terminated single-byte string of the executable's data that begins with
    // `prefix` (spec 04 Appendix C); empty when not found.
    QString findString(const QByteArray &prefix) const;
    QString string(int id, const QString &fallback = QString()) const { return m_strings.value(id, fallback); }

private:
    struct Item {
        quint32 rva = 0;
        quint32 size = 0;
    };
    bool walk(const QByteArray &exe, quint32 resourceBase, quint32 resourceEnd, QString *error);

    QByteArray m_exe;
    QHash<quint64, Item> m_items; // (type << 32 | id) -> first language
    QHash<int, QString> m_strings;
    struct Section {
        quint32 rva, virtualSize, rawPointer, rawSize;
    };
    QList<Section> m_sections;
    qsizetype rvaToOffset(quint32 rva) const;
};

} // namespace qe
