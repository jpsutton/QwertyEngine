// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/PcmClip.h"

#include "res/Wav.h"

#include "miniaudio.h"

namespace qe {

PcmClipPtr decodeWavClip(QByteArrayView wav, QString *error)
{
    auto reject = [&](const QString &why) -> PcmClipPtr {
        if (error)
            *error = why;
        return nullptr;
    };

    WavInfo info;
    QString why;
    if (!parseWav(wav, &info, &why))
        return reject(why);

    ma_decoder_config config = ma_decoder_config_init(ma_format_s16, 0, 0);
    const void *data = wav.constData();
    size_t size = size_t(wav.size());
    if (info.format == 0x0055) {
        // MP3 frames inside a RIFF header: hand the decoder the bare frame stream.
        config.encodingFormat = ma_encoding_format_mp3;
        data = wav.constData() + info.dataOffset;
        size = size_t(info.dataSize);
    } else if (info.format != 0x0001 && info.format != 0x0011) {
        return reject(QStringLiteral("unsupported WAVE format 0x%1").arg(info.format, 4, 16, QLatin1Char('0')));
    }

    ma_decoder decoder;
    if (ma_decoder_init_memory(data, size, &config, &decoder) != MA_SUCCESS)
        return reject(QStringLiteral("cannot open the sound for decoding"));

    auto clip = std::make_shared<PcmClip>();
    clip->channels = int(decoder.outputChannels);
    clip->sampleRate = int(decoder.outputSampleRate);
    const size_t frameBytes = size_t(clip->channels) * 2;
    constexpr ma_uint64 kChunk = 4096;
    QByteArray out;
    QByteArray buffer(int(kChunk * frameBytes), '\0');
    for (;;) {
        ma_uint64 got = 0;
        const ma_result r = ma_decoder_read_pcm_frames(&decoder, buffer.data(), kChunk, &got);
        out.append(buffer.constData(), qsizetype(got * frameBytes));
        if (r != MA_SUCCESS || got < kChunk)
            break;
        if (out.size() > 512 * 1024 * 1024) { // runaway stream
            ma_decoder_uninit(&decoder);
            return reject(QStringLiteral("sound is far too long"));
        }
    }
    ma_decoder_uninit(&decoder);
    clip->frames = qint64(out.size()) / qint64(frameBytes);
    clip->samples = out;
    if (clip->frames == 0)
        return reject(QStringLiteral("the sound decodes to nothing"));
    return clip;
}

} // namespace qe
