// SPDX-License-Identifier: GPL-3.0-or-later
#include "users/CustomLessons.h"

#include "users/UserStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>

namespace qe {

QString customExtension(int mode)
{
    return mode == 1 ? QStringLiteral("mct") : QStringLiteral("mcq");
}

static bool readLesson(const QString &path, LessonRecord *out)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    return readLessonFile(f.readAll(), out);
}

QList<CustomFile> listCustomLessons(const QString &dir, int mode)
{
    QList<CustomFile> out;
    const QDir d(dir);
    const QString ext = customExtension(mode);
    for (const QFileInfo &fi : d.entryInfoList(QDir::Files)) {
        if (fi.suffix().compare(ext, Qt::CaseInsensitive) != 0)
            continue;
        CustomFile c;
        c.fileName = fi.fileName();
        if (readLesson(fi.absoluteFilePath(), &c.lesson))
            out.append(c);
    }
    std::sort(out.begin(), out.end(), [](const CustomFile &a, const CustomFile &b) {
        const int c = a.lesson.title.compare(b.lesson.title, Qt::CaseInsensitive);
        return c != 0 ? c < 0 : a.fileName < b.fileName;
    });
    return out;
}

QString newCustomFileName(const QString &dir, const QDateTime &now, int mode)
{
    const QString ext = customExtension(mode);
    QString base = now.toString(QStringLiteral("MMddmmss"));
    const QDir d(dir);
    if (!d.exists(base + QLatin1Char('.') + ext))
        return base + QLatin1Char('.') + ext;
    // Collision: the 8th character becomes A, B, ... (a digit jumps straight to A).
    QChar c = base[7];
    for (;;) {
        c = c.isDigit() ? QLatin1Char('A') : QChar(c.unicode() + 1);
        if (c > QLatin1Char('Z'))
            return QString();
        base[7] = c;
        if (!d.exists(base + QLatin1Char('.') + ext))
            return base + QLatin1Char('.') + ext;
    }
}

bool saveCustomLesson(const QString &dir, const QString &fileName, const LessonRecord &lesson, QString *error)
{
    if (!QDir().mkpath(dir)) {
        if (error)
            *error = QStringLiteral("cannot create ") + dir;
        return false;
    }
    QFile f(dir + QLatin1Char('/') + fileName);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = f.errorString();
        return false;
    }
    LessonRecord stored = lesson;
    stored.optionFlags[15] = 1; // every file the original writes has L15 = 1 (spec 05 §6.2)
    f.write(writeLessonFile(stored));
    return true;
}

bool deleteCustomLesson(const UserStore &store, const QString &fileName, QString *error)
{
    const QString src = store.customDir() + QLatin1Char('/') + fileName;
    LessonRecord l;
    if (!readLesson(src, &l)) {
        if (error)
            *error = QStringLiteral("cannot read ") + src;
        return false;
    }
    if (!saveCustomLesson(store.toDeleteDir(), fileName, l, error))
        return false;
    if (!QFile::remove(src)) {
        if (error)
            *error = QStringLiteral("cannot delete ") + src;
        return false;
    }
    return true;
}

bool undeleteCustomLesson(const UserStore &store, const QString &fileName, QString *error)
{
    const QString src = store.toDeleteDir() + QLatin1Char('/') + fileName;
    LessonRecord l;
    if (!readLesson(src, &l)) {
        if (error)
            *error = QStringLiteral("cannot read ") + src;
        return false;
    }
    if (!saveCustomLesson(store.customDir(), fileName, l, error))
        return false;
    QFile::remove(src);
    return true;
}

QString defaultExportName(const QString &title, int mode)
{
    QString name;
    for (const QChar c : title) {
        if (c.isLetterOrNumber() && c.unicode() < 128)
            name += c;
        if (name.size() == 8)
            break;
    }
    return name + QLatin1Char('.') + customExtension(mode);
}

} // namespace qe
