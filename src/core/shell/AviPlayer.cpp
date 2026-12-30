// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/AviPlayer.h"

#ifdef QE_HAVE_MULTIMEDIA
#include <QAudioOutput>
#include <QDebug>
#include <QTimer>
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
    QTimer watchdog;      // warns when audio runs but no picture arrives
    int frames = 0;
    bool warnedNull = false;
};

AviPlayer::AviPlayer(Stage &stage, QObject *parent) : QObject(parent), m_impl(std::make_unique<Impl>()), m_stage(stage)
{
    m_impl->player.setAudioOutput(&m_impl->audio);
    m_impl->player.setVideoSink(&m_impl->sink);
    m_impl->watchdog.setSingleShot(true);
    m_impl->watchdog.setInterval(2500);
    connect(&m_impl->watchdog, &QTimer::timeout, this, [this]() {
        if (m_playing && m_impl->frames == 0)
            qWarning("AVI: no picture frames arrived (video stream: %d, audio stream: %d). Set QT_FFMPEG_DECODING_HW_DEVICE_TYPES=none "
                     "and run with QT_LOGGING_RULES=\"qt.multimedia.*=true\" to see why.",
                     int(m_impl->player.hasVideo()), int(m_impl->player.hasAudio()));
    });
    connect(&m_impl->sink, &QVideoSink::videoFrameChanged, this, [this](const QVideoFrame &frame) {
        if (!m_sprite || !frame.isValid())
            return;
        const QImage img = frame.toImage();
        if (img.isNull()) {
            if (!m_impl->warnedNull) {
                m_impl->warnedNull = true;
                qWarning("AVI: a %dx%d frame (pixel format %d) cannot be converted to an image", frame.width(), frame.height(),
                         int(frame.pixelFormat()));
            }
            return;
        }
        ++m_impl->frames;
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
    connect(&m_impl->player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &text) {
        qWarning("AVI: playback error: %s", qPrintable(text));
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
    m_impl->frames = 0;
    m_impl->warnedNull = false;
    m_impl->player.setSource(QUrl::fromLocalFile(path));
    m_impl->player.play();
    m_impl->watchdog.start();
    return true;
}

void AviPlayer::pause() { m_impl->player.pause(); }
void AviPlayer::resume() { m_impl->player.play(); }

void AviPlayer::stop()
{
    m_playing = false;
    m_impl->watchdog.stop();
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
