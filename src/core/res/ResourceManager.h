// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "res/TrcFile.h"

#include <QImage>
#include <QStringList>

#include <memory>
#include <vector>

namespace qe {

// All the original's resource containers opened together, in the order the
// original opens them (spec 02 §1, 03 §1 step 6). Ids are scoped per container,
// so feature code names its container; the open-order search of readAny() is for
// the few lookups the specs say use it.
class ResourceManager
{
public:
    // The containers, in open order (spec 03 §1 step 6).
    static const QStringList &containerNames();

    // Open every container found in `dir` (case-insensitively). Returns false and
    // sets *error when one is missing or damaged.
    bool openAll(const QString &dir, QString *error = nullptr);

    const std::vector<std::unique_ptr<TrcFile>> &containers() const { return m_files; }
    // By file name, with or without ".res", case-insensitive.
    const TrcFile *container(const QString &name) const;

    // Raw payloads. `container` is e.g. "mavis.res" or "mavis".
    QByteArray read(const QString &container, quint16 type, int id, QString *error = nullptr) const;
    QByteArray read(const QString &container, quint16 type, const QString &name, QString *error = nullptr) const;
    // First container in open order that has the object.
    QByteArray readAny(quint16 type, int id, QString *error = nullptr) const;
    QByteArray readAny(quint16 type, const QString &name, QString *error = nullptr) const;

    bool has(const QString &container, quint16 type, int id) const;
    bool has(const QString &container, quint16 type, const QString &name) const;

    // Type 0 objects decoded to images (see dibToImage).
    QImage bitmap(const QString &container, int id, QString *error = nullptr) const;
    QImage bitmapAny(int id, QString *error = nullptr) const;

private:
    std::vector<std::unique_ptr<TrcFile>> m_files;
};

} // namespace qe
