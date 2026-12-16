// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/GameInstall.h"

#include "res/FileUtil.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace qe {

bool GameInstall::open(const QString &runDir, QString *error)
{
    m_runDir = QDir::cleanPath(QDir(runDir).absolutePath());
    if (!m_resources.openAll(m_runDir, error))
        return false;

    const QString ini = resolveCaseInsensitive(m_runDir, QStringLiteral("mavis10.ini"));
    if (!ini.isEmpty())
        m_ini.load(ini);

    m_contentDir = resolveCaseInsensitive(m_runDir, QStringLiteral("Content"));
    m_musicDir = m_contentDir.isEmpty() ? QString() : resolveCaseInsensitive(m_contentDir, QStringLiteral("Music"));
    // The videos sit in `AVIs` on the disc root: beside Run, inside it, or one up.
    for (const QString &base : {m_runDir, QFileInfo(m_runDir).dir().absolutePath(),
                                QFileInfo(m_runDir).dir().absoluteFilePath(QStringLiteral(".."))}) {
        const QString dir = resolveCaseInsensitive(base, QStringLiteral("AVIs"));
        if (!dir.isEmpty()) {
            m_aviDir = dir;
            break;
        }
    }

    for (const QString &rel : {QStringLiteral("Win32/Mavis10.exe"), QStringLiteral("Mavis10.exe")}) {
        const QString exe = resolveCaseInsensitive(m_runDir, rel);
        if (!exe.isEmpty() && m_exe.load(exe)) {
            m_hasExe = true;
            break;
        }
    }

    if (m_userDir.isEmpty())
        m_userDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/users");
    return true;
}

QString GameInstall::dataFile(const QString &name) const
{
    return resolveCaseInsensitive(m_runDir, name);
}

QString GameInstall::contentFile(const QString &name) const
{
    return m_contentDir.isEmpty() ? QString() : resolveCaseInsensitive(m_contentDir, name);
}

QString GameInstall::musicFile(const QString &name) const
{
    return m_musicDir.isEmpty() ? QString() : resolveCaseInsensitive(m_musicDir, name);
}

QString GameInstall::aviFile(const QString &name) const
{
    return m_aviDir.isEmpty() ? QString() : resolveCaseInsensitive(m_aviDir, name);
}

bool GameInstall::digitalAudio() const
{
    const QString v = m_ini.value(QStringLiteral("Digital"), QStringLiteral("status"), QStringLiteral("1")).trimmed();
    return !(v == QLatin1String("0") || v.compare(QLatin1String("OFF"), Qt::CaseInsensitive) == 0);
}

} // namespace qe
