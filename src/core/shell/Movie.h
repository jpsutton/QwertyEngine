// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/AudioEngine.h"
#include "gfx/Stage.h"
#include "res/Flc.h"
#include "res/Smacker.h"

#include <QPoint>
#include <QString>

#include <functional>
#include <memory>

namespace qe {

// Plays a Smacker (.smk) or FLC (.flc) movie as one sprite on top of the stage (spec 07 §3.2,
// §3.3). The movie is driven by `update()` from the shell's idle pass.
class Movie
{
public:
    Movie(Stage &stage, AudioEngine &audio, std::function<qint64()> clock);
    ~Movie();

    // Open the file; false when it cannot be opened.
    bool open(const QString &path, const QPoint &pos, bool withAudio);
    // Start playing; `finished` runs once when the last frame was shown (not after stop()).
    void start(std::function<void()> finished);
    // Remove the picture and the sound without calling `finished`.
    void stop();
    bool playing() const { return m_playing; }
    // Keep the last frame on the stage after the end (until the movie object is destroyed).
    void setHoldLast(bool hold) { m_holdLast = hold; }
    bool holding() const { return m_holdLast && m_sprite; }
    // Advance to the frame that belongs to the clock; returns true while still playing.
    bool update();

    // The movie's size (for tests).
    QSize size() const { return m_size; }

private:
    bool decodeNext();
    void show();

    Stage &m_stage;
    AudioEngine &m_audio;
    std::function<qint64()> m_clock;
    SpritePtr m_sprite;
    SmackerFile m_smk;
    FlcDecoder m_flc;
    bool m_isSmk = false;
    QSize m_size;
    double m_frameMs = 100;
    int m_frames = 0, m_shown = -1;
    qint64 m_t0 = 0;
    bool m_playing = false;
    bool m_holdLast = false;
    std::function<void()> m_finished;
    PcmClipPtr m_clip;
    QPoint m_pos;
};

} // namespace qe
