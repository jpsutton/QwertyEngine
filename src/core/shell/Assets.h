// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/PcmClip.h"
#include "res/Dib.h"
#include "shell/GameInstall.h"

#include <QHash>
#include <QString>

namespace qe {

// Decoded resources, cached: bitmaps from the containers and sounds.
class Assets
{
public:
    explicit Assets(GameInstall &install) : m_install(install) {}

    GameInstall &install() { return m_install; }

    // A type-0 object of `container`; a null Bitmap when it does not exist.
    Bitmap bitmap(const QString &container, int id);
    Bitmap mavis(int id) { return bitmap(QStringLiteral("mavis.res"), id); }
    Bitmap ctrl(int id) { return bitmap(QStringLiteral("ctrl.res"), id); }
    // Control-panel bitmaps are looked up in any container (spec 03 §3).
    Bitmap anyBitmap(int id);

    // A sound object, decoded; null when missing or undecodable.
    PcmClipPtr sound(const QString &container, int id);
    PcmClipPtr sound(const QString &container, const QString &name);
    // The first container (in the music-name resolution order of spec 07 §2.4) that
    // holds a WAV object of that name.
    PcmClipPtr soundByNameAnywhere(const QString &name);
    // A loose WAV or MP3-in-WAV file below Content/Music, decoded (not cached).
    PcmClipPtr musicFile(const QString &name);

    // Text of a script object (type 1, scripts.res) by script file name.
    QString scriptText(const QString &fileName);

    // An embedded data object (type 1), e.g. an FLC or lesson text.
    QByteArray data(const QString &container, int id);
    QByteArray data(const QString &container, const QString &name);

private:
    GameInstall &m_install;
    QHash<QString, Bitmap> m_bitmaps;
    QHash<QString, PcmClipPtr> m_sounds;
};

} // namespace qe
