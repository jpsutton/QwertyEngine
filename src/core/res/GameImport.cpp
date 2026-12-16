// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/GameImport.h"

#include "res/FileUtil.h"
#include "res/IsoImage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStorageInfo>

namespace qe {

namespace {

bool hasMavisRes(const QString &dir)
{
    return !dir.isEmpty() && !resolveCaseInsensitive(dir, QStringLiteral("mavis.res")).isEmpty();
}

QString searchRunDir(const QString &dir, int depth)
{
    if (hasMavisRes(dir))
        return dir;
    if (depth <= 0)
        return QString();
    // A folder named Run is the likeliest place; then any subfolder.
    for (const QString &rel : {QStringLiteral("Run")}) {
        const QString run = resolveCaseInsensitive(dir, rel);
        if (!run.isEmpty() && QFileInfo(run).isDir() && hasMavisRes(run))
            return run;
    }
    const QStringList subs = QDir(dir).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &sub : subs) {
        const QString found = searchRunDir(dir + QLatin1Char('/') + sub, depth - 1);
        if (!found.isEmpty())
            return found;
    }
    return QString();
}

// The "dir/" prefix of `path` without its last component, "" for a top-level name.
QString parentPath(const QString &path)
{
    const int slash = path.lastIndexOf(QLatin1Char('/'));
    return slash <= 0 ? QString() : path.left(slash);
}

bool safePath(const QString &rel)
{
    for (const QString &part : rel.split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
        if (part == QLatin1String(".") || part == QLatin1String("..") || part.contains(QLatin1Char('\\')) || part.contains(QLatin1Char(':'))
            || part.contains(QChar(0)))
            return false;
    }
    return true;
}

// Copy one file of the image to `out` through a temporary file that is renamed when complete. On
// failure `*error` says why; it stays empty when `progress` cancelled the copy.
bool copyFile(IsoImage &iso, const IsoImage::Entry &entry, const QString &out, QString *error,
              const std::function<bool(quint64)> &progress)
{
    QSaveFile file(out);
    if (!file.open(QIODevice::WriteOnly)) {
        *error = QStringLiteral("%1 cannot be written: %2").arg(out, file.errorString());
        return false;
    }
    if (!iso.copyTo(entry, file, error, progress)) {
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        *error = QStringLiteral("%1 cannot be written: %2").arg(out, file.errorString());
        return false;
    }
    return true;
}

} // namespace

QString findRunDir(const QString &path)
{
    if (path.isEmpty() || !QFileInfo(path).isDir())
        return QString();
    return searchRunDir(QDir::cleanPath(QDir(path).absolutePath()), 3);
}

bool isDiscImagePath(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    return QFileInfo(path).isFile() && (suffix == QLatin1String("iso") || suffix == QLatin1String("img") || suffix == QLatin1String("bin"));
}

ImportResult importDiscImage(const QString &isoPath, const QString &destDir,
                             const std::function<bool(quint64, quint64, const QString &)> &progress)
{
    ImportResult result;
    IsoImage iso;
    if (!iso.open(isoPath, &result.error))
        return result;

    // The Run folder is the one holding mavis.res; the videos live in AVIs beside it or above it.
    QString runPath;
    bool found = false;
    for (const IsoImage::Entry &e : iso.entries()) {
        if (!e.isDir && e.path.section(QLatin1Char('/'), -1).compare(QLatin1String("mavis.res"), Qt::CaseInsensitive) == 0) {
            runPath = parentPath(e.path);
            found = true;
            break;
        }
    }
    if (!found) {
        result.error = QStringLiteral("This disc image does not hold the game's files (mavis.res was not found).");
        return result;
    }
    QString aviPath;
    for (QString base = runPath;; base = parentPath(base)) {
        for (const IsoImage::Entry &e : iso.entries()) {
            if (e.isDir && e.path.compare(base + QStringLiteral("/AVIs"), Qt::CaseInsensitive) == 0) {
                aviPath = e.path;
                break;
            }
        }
        if (!aviPath.isEmpty() || base.isEmpty())
            break;
    }

    struct Job {
        const IsoImage::Entry *entry;
        QString rel; // below destDir
    };
    QList<Job> jobs;
    quint64 total = 0;
    auto isUnder = [](const QString &path, const QString &dir) {
        return dir.isEmpty() ? path.startsWith(QLatin1Char('/')) : path.startsWith(dir + QLatin1Char('/'), Qt::CaseInsensitive);
    };
    for (const IsoImage::Entry &e : iso.entries()) {
        QString rel;
        if (isUnder(e.path, runPath))
            rel = QStringLiteral("Run/") + e.path.mid(runPath.size() + 1);
        else if (!aviPath.isEmpty() && isUnder(e.path, aviPath))
            rel = QStringLiteral("AVIs/") + e.path.mid(aviPath.size() + 1);
        else
            continue;
        if (!safePath(rel)) {
            result.error = QStringLiteral("The disc image holds a file name that cannot be used: %1").arg(e.path);
            return result;
        }
        jobs.append({&e, rel});
        total += e.isDir ? 0 : e.size;
    }

    // Copy into a temporary folder beside the target and swap it in when complete, so that an
    // interrupted import never leaves a half-filled game folder.
    const QString target = QDir::cleanPath(QDir(destDir).absolutePath());
    const QString partial = target + QStringLiteral(".partial");
    QDir(partial).removeRecursively();
    if (!QDir().mkpath(partial)) {
        result.error = QStringLiteral("The folder %1 cannot be created.").arg(partial);
        return result;
    }
    const QStorageInfo storage(partial);
    if (storage.isValid() && storage.bytesAvailable() >= 0 && quint64(storage.bytesAvailable()) < total + (16ull << 20)) {
        QDir(partial).removeRecursively();
        result.error = QStringLiteral("There is not enough free space for the game files: %1 MB are needed.").arg(total / (1024 * 1024) + 1);
        return result;
    }

    quint64 done = 0;
    for (const Job &job : std::as_const(jobs)) {
        const QString out = partial + QLatin1Char('/') + job.rel;
        if (job.entry->isDir) {
            QDir().mkpath(out);
            continue;
        }
        QDir().mkpath(QFileInfo(out).absolutePath());
        const quint64 before = done;
        QString err;
        // The file is closed (and an unfinished one removed) when copyFile returns, before any clean-up
        // below: Windows cannot delete a folder that still holds an open file.
        if (!copyFile(iso, *job.entry, out, &err, [&](quint64 n) { return !progress || progress(before + n, total, job.rel); })) {
            QDir(partial).removeRecursively();
            result.error = err;
            return result;
        }
        done += job.entry->size;
    }

    QDir(target).removeRecursively();
    if (!QDir().rename(partial, target)) {
        QDir(partial).removeRecursively();
        result.error = QStringLiteral("The copied game files cannot be moved to %1.").arg(target);
        return result;
    }
    result.runDir = target + QStringLiteral("/Run");
    if (!hasMavisRes(result.runDir)) {
        result.runDir.clear();
        result.error = QStringLiteral("The copy of the game files is incomplete (mavis.res is missing).");
    }
    return result;
}

} // namespace qe
