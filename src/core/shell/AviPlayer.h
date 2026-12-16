// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "gfx/Stage.h"

#include <QObject>
#include <QPoint>
#include <QString>

#include <functional>
#include <memory>

namespace qe {

// Plays an AVI (Indeo 3 video, IMA ADPCM audio) as a sprite on the stage, for the video viewer and
// the ergonomics videos (spec 07 §3.4). It needs Qt Multimedia with an FFmpeg backend; without it
// `available()` is false and nothing plays.
class AviPlayer : public QObject
{
    Q_OBJECT
public:
    AviPlayer(Stage &stage, QObject *parent = nullptr);
    ~AviPlayer() override;

    static bool available();

    // Start `path` with its top-left at `pos`; false when it cannot be started.
    bool play(const QString &path, const QPoint &pos);
    void pause();
    void resume();
    void stop();
    bool playing() const { return m_playing; }
    void setZ(int z) { m_z = z; }

    // Called with true when the end was reached, false on an error (never after stop()).
    std::function<void(bool)> onFinished;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
    Stage &m_stage;
    SpritePtr m_sprite;
    bool m_playing = false;
    int m_z = 20;
};

} // namespace qe
