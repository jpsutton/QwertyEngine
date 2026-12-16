// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

#include <functional>

namespace qe {

// Find the game's `Run` folder (the one holding mavis.res) in `path`: the folder itself, a `Run`
// folder inside it, or one a few levels below (a disc root, an install folder, a copy of the
// disc). Empty when there is none.
QString findRunDir(const QString &path);

// True for a path that names a disc image file (.iso, .img, .bin).
bool isDiscImagePath(const QString &path);

struct ImportResult {
    QString runDir;   // the Run folder of the imported copy; empty on failure
    QString error;    // why it failed; empty when the user cancelled
};

// Copy the game files an engine run needs out of the disc image `isoPath` into `destDir` (replacing
// an earlier copy there): the folder with mavis.res as `Run/` and the `AVIs` folder beside it, if
// the image has one. The installer and third-party programs on the disc are not copied.
// `progress(done, total, name)` is called while copying and returns false to cancel.
ImportResult importDiscImage(const QString &isoPath, const QString &destDir,
                             const std::function<bool(quint64 done, quint64 total, const QString &name)> &progress = {});

} // namespace qe
