// SPDX-License-Identifier: GPL-3.0-or-later
#include "users/UserStore.h"

#include "res/FileUtil.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>

namespace qe {

QString UserStore::customDir() const
{
    const QString found = resolveCaseInsensitive(m_dir, QStringLiteral("custom"));
    return found.isEmpty() ? m_dir + QStringLiteral("/custom") : found;
}

QString UserStore::toDeleteDir() const
{
    const QString base = customDir();
    const QString found = resolveCaseInsensitive(base, QStringLiteral("ToDelete"));
    return found.isEmpty() ? base + QStringLiteral("/ToDelete") : found;
}


QString UserStore::pathFor(const QString &fullName) const
{
    return m_dir + QLatin1Char('/') + fullName + QStringLiteral(".rec");
}

bool UserStore::validName(const QString &name)
{
    if (name.trimmed().isEmpty())
        return false;
    for (const QChar c : name) {
        if (!(c.isLetterOrNumber() || c == QLatin1Char(' ') || c == QLatin1Char('-')))
            return false;
    }
    return true;
}

bool UserStore::loadFile(const QString &path, UserRecord *out, QString *error) const
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error)
            *error = f.errorString();
        return false;
    }
    return readUserRecord(f.readAll(), out, error);
}

QList<UserStore::Entry> UserStore::list() const
{
    QList<Entry> out;
    const QDir dir(m_dir);
    for (const QString &name : dir.entryList({QStringLiteral("*.rec")}, QDir::Files)) {
        UserRecord rec;
        const QString path = dir.filePath(name);
        if (loadFile(path, &rec))
            out.append({rec.user.fullName, path});
    }
    std::sort(out.begin(), out.end(), [](const Entry &a, const Entry &b) {
        return a.fullName.compare(b.fullName, Qt::CaseInsensitive) < 0;
    });
    return out;
}

bool UserStore::exists(const QString &fullName) const
{
    return QFileInfo::exists(pathFor(fullName));
}

bool UserStore::load(const QString &fullName, UserRecord *out, QString *error) const
{
    return loadFile(pathFor(fullName), out, error);
}

bool UserStore::save(const UserRecord &record, QString *error) const
{
    if (record.user.fullName.isEmpty()) {
        if (error)
            *error = QStringLiteral("the user has no name");
        return false;
    }
    QDir().mkpath(m_dir);
    QFile f(pathFor(record.user.fullName));
    f.setPermissions(f.permissions() | QFileDevice::WriteOwner);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = f.errorString();
        return false;
    }
    f.write(writeUserRecord(record));
    return true;
}

bool UserStore::remove(const QString &fullName, QString *error) const
{
    QFile f(pathFor(fullName));
    if (!f.remove()) {
        if (error)
            *error = f.errorString();
        return false;
    }
    return true;
}

bool UserStore::importFile(const QString &path, QString *error) const
{
    UserRecord rec;
    if (!loadFile(path, &rec, error))
        return false;
    QDir().mkpath(m_dir);
    const QString target = m_dir + QLatin1Char('/') + QFileInfo(path).completeBaseName() + QStringLiteral(".rec");
    QFile::remove(target);
    if (!QFile::copy(path, target)) {
        if (error)
            *error = QStringLiteral("cannot copy the file");
        return false;
    }
    return true;
}

bool UserStore::exportFile(const QString &fullName, const QString &destination, QString *error) const
{
    QFile::remove(destination);
    if (!QFile::copy(pathFor(fullName), destination)) {
        if (error)
            *error = QStringLiteral("cannot write %1").arg(destination);
        return false;
    }
    return true;
}

void UserStore::purgeToDelete() const
{
    QDir(toDeleteDir()).removeRecursively();
}

} // namespace qe
