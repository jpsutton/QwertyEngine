// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "users/UserRecord.h"

#include <QDateTime>
#include <QList>
#include <QString>

namespace qe {

class UserStore;

// Custom lesson files (spec 05 §6.1, §6.5): one archived CLesson per file in the user's
// `custom` folder, `mcq` for Standard and `mct` for 10-key lessons.

struct CustomFile {
    QString fileName;     // without the folder
    LessonRecord lesson;
};

// "mcq" for typing mode 0, "mct" for 10-key.
QString customExtension(int mode);
// Every file of the mode in `dir`, sorted by title (case-insensitive).
QList<CustomFile> listCustomLessons(const QString &dir, int mode);
// A free file name `MMDDmmss.<ext>` for `now` (spec 05 §6.1); empty when none is free.
QString newCustomFileName(const QString &dir, const QDateTime &now, int mode);
// Write the lesson as `dir/fileName`, creating the folder.
bool saveCustomLesson(const QString &dir, const QString &fileName, const LessonRecord &lesson, QString *error = nullptr);
// Move a lesson to the to-delete folder (save a copy there, then delete the original).
bool deleteCustomLesson(const UserStore &store, const QString &fileName, QString *error = nullptr);
// Move a lesson back from the to-delete folder.
bool undeleteCustomLesson(const UserStore &store, const QString &fileName, QString *error = nullptr);
// Default export name: the first 8 alphanumeric characters of the title + "." + ext.
QString defaultExportName(const QString &title, int mode);

} // namespace qe
