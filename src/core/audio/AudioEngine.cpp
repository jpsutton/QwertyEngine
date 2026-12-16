// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/AudioEngine.h"

#include "miniaudio.h"

#include <array>
#include <list>
#include <memory>

namespace qe {

namespace {

// One playing sound: the buffer that feeds it and the miniaudio sound object.
struct Voice {
    PcmClipPtr clip;
    ma_audio_buffer buffer{};
    ma_sound sound{};
    bool initialised = false;

    ~Voice() { release(); }
    void release()
    {
        if (!initialised)
            return;
        ma_sound_uninit(&sound);
        ma_audio_buffer_uninit(&buffer);
        initialised = false;
    }
    bool start(ma_engine *engine, const PcmClipPtr &c, bool loop)
    {
        clip = c;
        ma_audio_buffer_config cfg = ma_audio_buffer_config_init(
            ma_format_s16, ma_uint32(c->channels), ma_uint64(c->frames), c->samples.constData(), nullptr);
        cfg.sampleRate = ma_uint32(c->sampleRate);
        if (ma_audio_buffer_init(&cfg, &buffer) != MA_SUCCESS)
            return false;
        if (ma_sound_init_from_data_source(engine, &buffer, 0, nullptr, &sound) != MA_SUCCESS) {
            ma_audio_buffer_uninit(&buffer);
            return false;
        }
        initialised = true;
        ma_sound_set_looping(&sound, loop ? MA_TRUE : MA_FALSE);
        ma_sound_start(&sound);
        return true;
    }
    bool finished() const { return !initialised || ma_sound_at_end(&sound) || !ma_sound_is_playing(&sound); }
};

} // namespace

struct AudioEngine::Impl {
    ma_engine engine{};
    bool open = false;
    bool paused = false;

    std::unique_ptr<Voice> voice;
    std::list<std::unique_ptr<Voice>> dying; // faded-out voices and music until they end
    std::unique_ptr<Voice> music;
    QString musicKey;
    std::array<std::unique_ptr<Voice>, 10> effects;
    int effectCursor = 0;
};

AudioEngine::AudioEngine() : d(std::make_unique<Impl>()) {}

AudioEngine::~AudioEngine()
{
    close();
}

bool AudioEngine::open(bool withoutDevice)
{
    if (d->open)
        return true;
    ma_engine_config cfg = ma_engine_config_init();
    cfg.channels = 2;
    cfg.sampleRate = 22050; // the original opened its output as 16-bit stereo 22.05 kHz
    cfg.noDevice = withoutDevice ? MA_TRUE : MA_FALSE;
    if (ma_engine_init(&cfg, &d->engine) != MA_SUCCESS)
        return false;
    d->open = true;
    return true;
}

bool AudioEngine::isOpen() const
{
    return d->open;
}

void AudioEngine::close()
{
    if (!d->open)
        return;
    d->voice.reset();
    d->music.reset();
    d->dying.clear();
    for (auto &e : d->effects)
        e.reset();
    ma_engine_uninit(&d->engine);
    d->open = false;
}

void AudioEngine::playVoice(const PcmClipPtr &clip)
{
    if (!d->open || !clip)
        return;
    d->voice.reset(); // a new voice stops the current one immediately
    auto v = std::make_unique<Voice>();
    if (v->start(&d->engine, clip, false))
        d->voice = std::move(v);
}

void AudioEngine::stopVoice(int fadeMs)
{
    if (!d->voice)
        return;
    if (fadeMs <= 0) {
        d->voice.reset();
        return;
    }
    ma_sound_stop_with_fade_in_milliseconds(&d->voice->sound, ma_uint64(fadeMs));
    d->dying.push_back(std::move(d->voice));
}

bool AudioEngine::voicePlaying() const
{
    return d->voice && !d->voice->finished();
}

void AudioEngine::playMusic(const QString &key, const PcmClipPtr &clip, bool loop, int fadeMs)
{
    if (!d->open || !clip)
        return;
    if (d->music && d->musicKey == key) {
        // The track that is already current just continues (or resumes).
        if (!ma_sound_is_playing(&d->music->sound) && !ma_sound_at_end(&d->music->sound))
            ma_sound_start(&d->music->sound);
        return;
    }
    stopMusic(0);
    auto m = std::make_unique<Voice>();
    if (!m->start(&d->engine, clip, loop))
        return;
    if (fadeMs > 0)
        ma_sound_set_fade_in_milliseconds(&m->sound, 0.0f, 1.0f, ma_uint64(fadeMs));
    d->music = std::move(m);
    d->musicKey = key;
}

void AudioEngine::stopMusic(int fadeMs)
{
    if (!d->music) {
        d->musicKey.clear();
        return;
    }
    if (fadeMs > 0) {
        ma_sound_stop_with_fade_in_milliseconds(&d->music->sound, ma_uint64(fadeMs));
        d->dying.push_back(std::move(d->music));
    } else {
        d->music.reset();
    }
    d->musicKey.clear();
}

bool AudioEngine::musicPlaying() const
{
    return d->music && !d->music->finished();
}

QString AudioEngine::currentMusic() const
{
    return d->music ? d->musicKey : QString();
}

void AudioEngine::playEffect(const PcmClipPtr &clip)
{
    if (!d->open || !clip)
        return;
    const int n = int(d->effects.size());
    int slot = -1;
    for (int i = 0; i < n; ++i) {
        const int s = (d->effectCursor + i) % n;
        if (!d->effects[size_t(s)] || d->effects[size_t(s)]->finished()) {
            slot = s;
            break;
        }
    }
    if (slot < 0)
        slot = d->effectCursor; // all busy: cut the next one in rotation
    d->effects[size_t(slot)].reset();
    auto v = std::make_unique<Voice>();
    if (v->start(&d->engine, clip, false))
        d->effects[size_t(slot)] = std::move(v);
    d->effectCursor = (slot + 1) % n;
}

int AudioEngine::effectsPlaying() const
{
    int n = 0;
    for (const auto &e : d->effects) {
        if (e && !e->finished())
            ++n;
    }
    return n;
}

void AudioEngine::setPaused(bool paused)
{
    if (!d->open || d->paused == paused)
        return;
    d->paused = paused;
    if (paused)
        ma_engine_stop(&d->engine);
    else
        ma_engine_start(&d->engine);
}

void AudioEngine::tick()
{
    if (!d->open)
        return;
    for (auto it = d->dying.begin(); it != d->dying.end();) {
        if ((*it)->finished())
            it = d->dying.erase(it);
        else
            ++it;
    }
    if (d->voice && d->voice->finished() && !d->paused)
        d->voice.reset();
    if (d->music && !d->paused && !ma_sound_is_playing(&d->music->sound) && ma_sound_at_end(&d->music->sound)) {
        d->music.reset();
        d->musicKey.clear();
    }
    for (auto &e : d->effects) {
        if (e && e->finished() && !d->paused)
            e.reset();
    }
}

} // namespace qe
