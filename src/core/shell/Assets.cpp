// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Assets.h"

#include "shell/ScreenScript.h"

#include <QFile>

namespace qe {

Bitmap Assets::bitmap(const QString &container, int id)
{
    const QString key = container.toLower() + QLatin1Char('#') + QString::number(id);
    const auto it = m_bitmaps.constFind(key);
    if (it != m_bitmaps.constEnd())
        return it.value();
    Bitmap b;
    const QByteArray dib = m_install.resources().read(container, quint16(ResType::Bitmap), id);
    if (!dib.isNull())
        b = dibToBitmap(dib);
    m_bitmaps.insert(key, b);
    return b;
}

Bitmap Assets::anyBitmap(int id)
{
    const QString key = QStringLiteral("*#") + QString::number(id);
    const auto it = m_bitmaps.constFind(key);
    if (it != m_bitmaps.constEnd())
        return it.value();
    Bitmap b;
    const QByteArray dib = m_install.resources().readAny(quint16(ResType::Bitmap), id);
    if (!dib.isNull())
        b = dibToBitmap(dib);
    m_bitmaps.insert(key, b);
    return b;
}

PcmClipPtr Assets::sound(const QString &container, int id)
{
    const QString key = container.toLower() + QLatin1Char('#') + QString::number(id);
    const auto it = m_sounds.constFind(key);
    if (it != m_sounds.constEnd())
        return it.value();
    PcmClipPtr clip;
    const QByteArray wav = m_install.resources().read(container, quint16(ResType::Sound), id);
    if (!wav.isNull())
        clip = decodeWavClip(wav);
    m_sounds.insert(key, clip);
    return clip;
}

PcmClipPtr Assets::sound(const QString &container, const QString &name)
{
    const QString key = container.toLower() + QLatin1Char('#') + name.toLower();
    const auto it = m_sounds.constFind(key);
    if (it != m_sounds.constEnd())
        return it.value();
    PcmClipPtr clip;
    const QByteArray wav = m_install.resources().read(container, quint16(ResType::Sound), name);
    if (!wav.isNull())
        clip = decodeWavClip(wav);
    m_sounds.insert(key, clip);
    return clip;
}

PcmClipPtr Assets::soundByNameAnywhere(const QString &name)
{
    static const QStringList order = {QStringLiteral("sound.res"),   QStringLiteral("chaml.res"),
                                      QStringLiteral("grocery.res"), QStringLiteral("sub.res"),
                                      QStringLiteral("fly.res"),     QStringLiteral("penguin.res"),
                                      QStringLiteral("race.res"),    QStringLiteral("space.res"),
                                      QStringLiteral("creatlab.res")};
    for (const QString &c : order) {
        if (m_install.resources().has(c, quint16(ResType::Sound), name))
            return sound(c, name);
    }
    return nullptr;
}

PcmClipPtr Assets::musicFile(const QString &name)
{
    const QString path = m_install.musicFile(name);
    if (path.isEmpty())
        return nullptr;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return nullptr;
    return decodeWavClip(f.readAll());
}

QString Assets::scriptText(const QString &fileName)
{
    const QByteArray raw = m_install.resources().read(QStringLiteral("scripts.res"), quint16(ResType::Data),
                                                      scriptObjectName(fileName));
    return QString::fromLatin1(raw);
}

QByteArray Assets::data(const QString &container, int id)
{
    return m_install.resources().read(container, quint16(ResType::Data), id);
}

QByteArray Assets::data(const QString &container, const QString &name)
{
    return m_install.resources().read(container, quint16(ResType::Data), name);
}

} // namespace qe
