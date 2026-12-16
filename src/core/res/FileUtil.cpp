// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/FileUtil.h"

#include <QDir>
#include <QFileInfo>

namespace qe {

QString resolveCaseInsensitive(const QString &base, const QString &relative)
{
    QString current = QDir::cleanPath(base);
    const QStringList parts = QString(relative).replace(QLatin1Char('\\'), QLatin1Char('/')).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        if (part == QLatin1String("."))
            continue;
        // Look the name up in the directory listing, so that the result carries the spelling on
        // disk even on a case-insensitive file system (where an exists() check would accept any case).
        const QDir dir(current);
        QString found;
        const QStringList names = dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        for (const QString &name : names) {
            if (name == part) {
                found = name;
                break;
            }
            if (found.isEmpty() && name.compare(part, Qt::CaseInsensitive) == 0)
                found = name;
        }
        if (found.isEmpty())
            return QString();
        current += QLatin1Char('/') + found;
    }
    return current;
}

} // namespace qe
