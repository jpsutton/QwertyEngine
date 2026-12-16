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
        const QString direct = current + QLatin1Char('/') + part;
        if (QFileInfo::exists(direct)) {
            current = direct;
            continue;
        }
        const QDir dir(current);
        QString found;
        const QStringList names = dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
        for (const QString &name : names) {
            if (name.compare(part, Qt::CaseInsensitive) == 0) {
                found = name;
                break;
            }
        }
        if (found.isEmpty())
            return QString();
        current += QLatin1Char('/') + found;
    }
    return current;
}

} // namespace qe
