// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/IniFile.h"

#include <QFile>

namespace qe {

QString IniFile::makeKey(const QString &section, const QString &key)
{
    return section.trimmed().toLower() + QLatin1Char('\n') + key.trimmed().toLower();
}

bool IniFile::load(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    // The files are Windows-1252; the keys and values this engine reads are ASCII.
    parse(QString::fromLatin1(f.readAll()));
    return true;
}

void IniFile::parse(const QString &text)
{
    m_values.clear();
    QString section;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char(';')))
            continue;
        if (line.startsWith(QLatin1Char('['))) {
            const int end = line.indexOf(QLatin1Char(']'));
            section = line.mid(1, end < 0 ? -1 : end - 1);
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0)
            continue;
        QString value = line.mid(eq + 1).trimmed();
        // GetPrivateProfileString drops one pair of quotes around a value.
        if (value.size() >= 2 && value.startsWith(QLatin1Char('"')) && value.endsWith(QLatin1Char('"')))
            value = value.mid(1, value.size() - 2);
        m_values.insert(makeKey(section, line.left(eq)), value);
    }
}

bool IniFile::contains(const QString &section, const QString &key) const
{
    return m_values.contains(makeKey(section, key));
}

QString IniFile::value(const QString &section, const QString &key, const QString &fallback) const
{
    return m_values.value(makeKey(section, key), fallback);
}

int IniFile::intValue(const QString &section, const QString &key, int fallback) const
{
    bool ok = false;
    const int v = value(section, key).toInt(&ok);
    return ok ? v : fallback;
}

} // namespace qe
