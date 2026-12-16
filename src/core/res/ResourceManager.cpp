// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/ResourceManager.h"

#include "res/Dib.h"
#include "res/FileUtil.h"

namespace qe {

const QStringList &ResourceManager::containerNames()
{
    static const QStringList names = {
        QStringLiteral("mavis.res"),   QStringLiteral("ctrl.res"),    QStringLiteral("lesson.res"),
        QStringLiteral("sound.res"),   QStringLiteral("anim.res"),    QStringLiteral("practice.res"),
        QStringLiteral("chaml.res"),   QStringLiteral("grocery.res"), QStringLiteral("sub.res"),
        QStringLiteral("fly.res"),     QStringLiteral("penguin.res"), QStringLiteral("race.res"),
        QStringLiteral("space.res"),   QStringLiteral("scripts.res"), QStringLiteral("creatlab.res"),
    };
    return names;
}

bool ResourceManager::openAll(const QString &dir, QString *error)
{
    m_files.clear();
    for (const QString &name : containerNames()) {
        const QString path = resolveCaseInsensitive(dir, name);
        if (path.isEmpty()) {
            if (error)
                *error = QStringLiteral("cannot find %1 in %2").arg(name, dir);
            return false;
        }
        auto file = std::make_unique<TrcFile>();
        if (!file->open(path, error))
            return false;
        m_files.push_back(std::move(file));
    }
    return true;
}

const TrcFile *ResourceManager::container(const QString &name) const
{
    QString wanted = name.toLower();
    if (!wanted.endsWith(QLatin1String(".res")))
        wanted += QLatin1String(".res");
    for (const auto &f : m_files) {
        if (f->fileName().toLower() == wanted)
            return f.get();
    }
    return nullptr;
}

QByteArray ResourceManager::read(const QString &container, quint16 type, int id, QString *error) const
{
    const TrcFile *f = this->container(container);
    if (!f) {
        if (error)
            *error = QStringLiteral("container %1 is not open").arg(container);
        return QByteArray();
    }
    return f->read(type, id, error);
}

QByteArray ResourceManager::read(const QString &container, quint16 type, const QString &name, QString *error) const
{
    const TrcFile *f = this->container(container);
    if (!f) {
        if (error)
            *error = QStringLiteral("container %1 is not open").arg(container);
        return QByteArray();
    }
    return f->read(type, name, error);
}

QByteArray ResourceManager::readAny(quint16 type, int id, QString *error) const
{
    for (const auto &f : m_files) {
        if (f->find(type, id))
            return f->read(type, id, error);
    }
    if (error)
        *error = QStringLiteral("no object of type %1 with id %2 in any container").arg(type).arg(id);
    return QByteArray();
}

QByteArray ResourceManager::readAny(quint16 type, const QString &name, QString *error) const
{
    for (const auto &f : m_files) {
        if (f->find(type, name))
            return f->read(type, name, error);
    }
    if (error)
        *error = QStringLiteral("no object of type %1 named %2 in any container").arg(type).arg(name);
    return QByteArray();
}

bool ResourceManager::has(const QString &container, quint16 type, int id) const
{
    const TrcFile *f = this->container(container);
    return f && f->find(type, id);
}

bool ResourceManager::has(const QString &container, quint16 type, const QString &name) const
{
    const TrcFile *f = this->container(container);
    return f && f->find(type, name);
}

QImage ResourceManager::bitmap(const QString &container, int id, QString *error) const
{
    const QByteArray dib = read(container, quint16(ResType::Bitmap), id, error);
    if (dib.isNull())
        return QImage();
    return dibToImage(dib, error);
}

QImage ResourceManager::bitmapAny(int id, QString *error) const
{
    const QByteArray dib = readAny(quint16(ResType::Bitmap), id, error);
    if (dib.isNull())
        return QImage();
    return dibToImage(dib, error);
}

} // namespace qe
