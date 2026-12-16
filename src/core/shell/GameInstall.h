// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "res/IniFile.h"
#include "res/PeResources.h"
#include "res/ResourceManager.h"

#include <QString>

namespace qe {

// The user's own copy of the original game: the folder with the resource
// containers (the original's `Run` directory) and what hangs off it (spec 01 §1,
// 03 §2). Paths the original's INI holds are developer paths, so everything is
// derived from the folder instead; the INI is read for its other settings.
class GameInstall
{
public:
    // Open the install in `runDir`. Needs all 15 containers; the executable's
    // resources are optional (strings fall back to empty text).
    bool open(const QString &runDir, QString *error = nullptr);

    const QString &runDir() const { return m_runDir; }
    ResourceManager &resources() { return m_resources; }
    const ResourceManager &resources() const { return m_resources; }
    const IniFile &ini() const { return m_ini; }
    const PeResources &exe() const { return m_exe; }
    bool hasExe() const { return m_hasExe; }

    // STRINGTABLE text of the original executable (spec 02 §6).
    QString str(int id) const { return m_exe.string(id); }
    // A hard-coded text of the executable's data, by its beginning (spec 04 Appendix C);
    // `fallback` is used when the executable lacks it.
    QString exeText(const char *prefix, const QString &fallback = QString()) const
    {
        const QString s = m_hasExe ? m_exe.findString(prefix) : QString();
        return s.isEmpty() ? fallback : s;
    }

    // Directories and files, resolved case-insensitively; empty when absent.
    QString contentDir() const { return m_contentDir; }   // Content/ : movies, animations, credits bitmap
    QString musicDir() const { return m_musicDir; }       // Content/Music/
    QString aviDir() const { return m_aviDir; }           // AVIs/ (on the disc root)
    QString dataFile(const QString &name) const;          // MUSICBKG.vcf, VCRAVI.vcf, ...
    QString contentFile(const QString &name) const;       // a loose file below Content/
    QString musicFile(const QString &name) const;
    QString aviFile(const QString &name) const;

    // `[Digital] status`: "0" or "OFF" disables digital audio (spec 07 §2.2).
    bool digitalAudio() const;

    // Where the engine keeps per-user data. By default the platform's application
    // data location; `setUserDir` overrides it (the original used `<Run>/MavUser`).
    QString userDir() const { return m_userDir; }
    void setUserDir(const QString &dir) { m_userDir = dir; }

private:
    QString m_runDir;
    ResourceManager m_resources;
    IniFile m_ini;
    PeResources m_exe;
    bool m_hasExe = false;
    QString m_contentDir, m_musicDir, m_aviDir, m_userDir;
};

} // namespace qe
