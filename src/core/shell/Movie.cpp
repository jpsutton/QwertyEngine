// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Movie.h"

#include <QFile>

namespace qe {

Movie::Movie(Stage &stage, AudioEngine &audio, std::function<qint64()> clock)
    : m_stage(stage), m_audio(audio), m_clock(std::move(clock))
{
}

Movie::~Movie()
{
    stop();
}

bool Movie::open(const QString &path, const QPoint &pos, bool withAudio)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    const QByteArray data = f.readAll();
    m_pos = pos;
    m_isSmk = data.left(3) == "SMK";
    if (m_isSmk) {
        if (!m_smk.open(data))
            return false;
        m_size = QSize(m_smk.width(), m_smk.height());
        m_frameMs = m_smk.frameMs();
        m_frames = m_smk.frameCount();
        if (withAudio) {
            for (int t = 0; t < 7 && !m_clip; ++t) {
                if (!m_smk.hasAudio(t))
                    continue;
                const SmackerFile::Audio a = m_smk.audio(t);
                if (a.pcm.isEmpty() || a.rate <= 0)
                    continue;
                auto clip = std::make_shared<PcmClip>();
                clip->channels = a.channels;
                clip->sampleRate = a.rate;
                if (a.bits == 16) {
                    clip->samples = a.pcm;
                } else {
                    clip->samples.resize(a.pcm.size() * 2);
                    auto *out = reinterpret_cast<qint16 *>(clip->samples.data());
                    for (int i = 0; i < a.pcm.size(); ++i)
                        out[i] = qint16((int(uchar(a.pcm[i])) - 128) << 8);
                }
                clip->frames = clip->samples.size() / (2 * clip->channels);
                m_clip = clip;
            }
        }
    } else {
        if (!m_flc.load(data))
            return false;
        m_size = QSize(m_flc.width(), m_flc.height());
        m_frameMs = m_flc.frameDelayMs();
        m_frames = m_flc.frameCount();
    }
    return m_frames > 0;
}

void Movie::start(std::function<void()> finished)
{
    m_finished = std::move(finished);
    m_playing = true;
    m_shown = -1;
    m_t0 = m_clock();
    m_sprite = std::make_shared<Sprite>();
    m_sprite->pos = m_pos;
    m_sprite->z = 9000;
    m_sprite->opaque = true;
    m_sprite->passThrough = true;
    m_sprite->image = QImage(m_size, QImage::Format_ARGB32_Premultiplied);
    m_sprite->image.fill(Qt::black);
    m_sprite->source = m_sprite->image.rect();
    m_stage.add(m_sprite);
    if (m_clip)
        m_audio.playEffect(m_clip);
    update();
}

void Movie::stop()
{
    if (m_sprite) {
        m_stage.remove(m_sprite);
        m_sprite.reset();
    }
    m_playing = false;
    m_finished = nullptr;
}

bool Movie::decodeNext()
{
    if (m_isSmk)
        return m_smk.nextFrame();
    return m_flc.nextFrame();
}

void Movie::show()
{
    QImage idx;
    if (m_isSmk) {
        idx = QImage(reinterpret_cast<const uchar *>(m_smk.pixels().constData()), m_size.width(), m_size.height(), m_size.width(),
                     QImage::Format_Indexed8);
        QList<QRgb> table;
        table.reserve(256);
        for (quint32 c : m_smk.palette())
            table.append(c);
        idx.setColorTable(table);
    } else {
        idx = m_flc.image();
    }
    m_sprite->image = idx.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    m_sprite->source = m_sprite->image.rect();
    m_stage.touch();
}

bool Movie::update()
{
    if (!m_playing)
        return false;
    const int target = int(double(m_clock() - m_t0) / m_frameMs);
    if (target >= m_frames) {
        // Show the last frame once, then finish.
        while (m_shown + 1 < m_frames && decodeNext())
            ++m_shown;
        if (m_shown >= 0)
            show();
        auto done = std::move(m_finished);
        if (m_holdLast) {
            m_playing = false; // the picture stays until this object is destroyed
            m_finished = nullptr;
            m_sprite->z = 900; // under the dialogs (z 1000)
            m_stage.resort();
        } else {
            stop();
        }
        if (done)
            done();
        return false;
    }
    bool decoded = false;
    while (m_shown < target && decodeNext()) {
        ++m_shown;
        decoded = true;
    }
    if (decoded)
        show();
    return true;
}

} // namespace qe
