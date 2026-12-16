// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/AviPlayer.h"

#ifdef QE_HAVE_MULTIMEDIA
#include <QAudioOutput>
#include <QMediaPlayer>
#include <QUrl>
#include <QVideoFrame>
#include <QVideoSink>
#endif

namespace qe {

#ifdef QE_HAVE_MULTIMEDIA

struct AviPlayer::Impl {
    QMediaPlayer player;
    QAudioOutput audio;
    QVideoSink sink;
};

AviPlayer::AviPlayer(Stage &stage, QObject *parent) : QObject(parent), m_impl(std::make_unique<Impl>()), m_stage(stage)
{
    m_impl->player.setAudioOutput(&m_impl->audio);
    m_impl->player.setVideoSink(&m_impl->sink);
    connect(&m_impl->sink, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame &frame) {
        if (!m_sprite || !frame.isValid())
            return;
        const QImage img = frame.toImage();
        if (img.isNull())
            return;
        m_sprite->image = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        m_sprite->source = m_sprite->image.rect();
        m_stage.touch();
    });
    connect(&m_impl->player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia && m_playing) {
            m_playing = false;
            if (onFinished)
                onFinished(true);
        }
    });
    connect(&m_impl->player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &) {
        if (m_playing) {
            m_playing = false;
            if (onFinished)
                onFinished(false);
        }
    });
}

AviPlayer::~AviPlayer()
{
    stop();
}

bool AviPlayer::available() { return true; }

bool AviPlayer::play(const QString &path, const QPoint &pos)
{
    stop();
    m_sprite = std::make_shared<Sprite>();
    m_sprite->pos = pos;
    m_sprite->z = m_z;
    m_sprite->opaque = true;
    m_sprite->passThrough = true;
    m_sprite->image = QImage(QSize(320, 240), QImage::Format_ARGB32_Premultiplied);
    m_sprite->image.fill(Qt::black);
    m_sprite->source = m_sprite->image.rect();
    m_stage.add(m_sprite);
    m_playing = true;
    m_impl->player.setSource(QUrl::fromLocalFile(path));
    m_impl->player.play();
    return true;
}

void AviPlayer::pause() { m_impl->player.pause(); }
void AviPlayer::resume() { m_impl->player.play(); }

void AviPlayer::stop()
{
    m_playing = false;
    m_impl->player.stop();
    if (m_sprite) {
        m_stage.remove(m_sprite);
        m_sprite.reset();
    }
}

#else

struct AviPlayer::Impl {};

AviPlayer::AviPlayer(Stage &stage, QObject *parent) : QObject(parent), m_stage(stage) {}
AviPlayer::~AviPlayer() = default;
bool AviPlayer::available() { return false; }
bool AviPlayer::play(const QString &, const QPoint &) { return false; }
void AviPlayer::pause() {}
void AviPlayer::resume() {}
void AviPlayer::stop() { m_playing = false; }

#endif

} // namespace qe
