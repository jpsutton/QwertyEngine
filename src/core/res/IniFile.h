// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QString>

namespace qe {

// A Windows INI file as the original read it: section and key names are
// case-insensitive, values are trimmed, lines starting with `;` are comments
// (spec 03 §2). Read only.
class IniFile
{
public:
    bool load(const QString &path);
    // Parse text directly (used by tests).
    void parse(const QString &text);

    bool contains(const QString &section, const QString &key) const;
    QString value(const QString &section, const QString &key, const QString &fallback = QString()) const;
    int intValue(const QString &section, const QString &key, int fallback) const;

private:
    static QString makeKey(const QString &section, const QString &key);
    QHash<QString, QString> m_values;
};

} // namespace qe
