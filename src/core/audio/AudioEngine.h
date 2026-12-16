// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/PcmClip.h"

#include <QString>

#include <memory>

namespace qe {

// The mixer of spec 07 §2.1: three logical groups on one output.
//  - voice: one audible at a time; starting a voice stops the current one at once
//    (stopVoice() can fade it out instead);
//  - music: one stream, looped or played once; asking for the track that is
//    already current just lets it go on;
//  - effects: ten slots; a new effect takes the first idle slot from a moving
//    cursor, or cuts the next one in rotation when all are busy.
// Whether a group is allowed to sound at all (the user's Voice / Music / Sound
// effects switches, `[Digital] status`) is decided by the caller.
class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();
    AudioEngine(const AudioEngine &) = delete;
    AudioEngine &operator=(const AudioEngine &) = delete;

    // Open the output device. When it cannot be opened the engine stays silent
    // and every call is a no-op (spec 07 §2.2). `withoutDevice` runs the mixer
    // with no output, for tests.
    bool open(bool withoutDevice = false);
    bool isOpen() const;
    void close();

    void playVoice(const PcmClipPtr &clip);
    // Fade the current voice out over `fadeMs` (0: stop at once).
    void stopVoice(int fadeMs = 0);
    bool voicePlaying() const;

    // `key` identifies the track: the same key while it is current continues it.
    void playMusic(const QString &key, const PcmClipPtr &clip, bool loop, int fadeMs = 0);
    void stopMusic(int fadeMs = 0);
    bool musicPlaying() const;
    QString currentMusic() const;

    void playEffect(const PcmClipPtr &clip);
    int effectsPlaying() const;

    // Application deactivation pauses all audio; activation resumes it.
    void setPaused(bool paused);

    // Release finished sounds. Call from a timer (about every 50 ms).
    void tick();

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

} // namespace qe
