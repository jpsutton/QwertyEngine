// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "users/UserRecord.h"

#include <QList>
#include <QString>

namespace qe {

// The folder of user records (spec 05 §2): `<Full Name>.rec` files, one custom
// lesson folder, and the to-delete folder.
class UserStore
{
public:
    explicit UserStore(const QString &dir) : m_dir(dir) {}

    struct Entry {
        QString fullName; // the name stored in the file, not the file name
        QString path;
    };

    const QString &dir() const { return m_dir; }
    QString pathFor(const QString &fullName) const;
    // The custom-lesson folder keeps the spelling it has on disk (`Custom` on the disc, `custom` in the
    // spec): both are accepted, new folders are written as `custom`.
    QString customDir() const;
    QString toDeleteDir() const;

    // All valid users, sorted case-insensitively by full name.
    QList<Entry> list() const;
    bool exists(const QString &fullName) const;
    bool load(const QString &fullName, UserRecord *out, QString *error = nullptr) const;
    bool loadFile(const QString &path, UserRecord *out, QString *error = nullptr) const;
    bool save(const UserRecord &record, QString *error = nullptr) const;
    bool remove(const QString &fullName, QString *error = nullptr) const;
    // Import a record file: copies it in as `<file title>.rec`. Fails when it is not
    // a valid user file.
    bool importFile(const QString &path, QString *error = nullptr) const;
    bool exportFile(const QString &fullName, const QString &destination, QString *error = nullptr) const;

    // Names may hold letters, digits, spaces and hyphens only (spec 05 §2).
    static bool validName(const QString &name);

    // Empty and remove the custom/ToDelete folder (spec 05 §6.5).
    void purgeToDelete() const;

private:
    QString m_dir;
};

} // namespace qe
