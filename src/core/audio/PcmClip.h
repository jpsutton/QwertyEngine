// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QString>

#include <memory>

namespace qe {

// A decoded sound: signed 16-bit interleaved samples.
struct PcmClip {
    int channels = 0;
    int sampleRate = 0;
    qint64 frames = 0;
    QByteArray samples; // frames * channels * 2 bytes

    qint64 durationMs() const { return sampleRate > 0 ? frames * 1000 / sampleRate : 0; }
};
using PcmClipPtr = std::shared_ptr<const PcmClip>;

// Decode a complete RIFF WAVE file as the original's sounds are stored (spec 01
// §6.4, 07 §1.1): 8/16-bit PCM (0x0001), IMA ADPCM (0x0011) and MPEG Layer 3
// wrapped in WAVE (0x0055, where the `data` chunk holds a plain MP3 frame
// stream and the header's sample counts are not trusted). Returns null with
// *error set when the data is damaged.
PcmClipPtr decodeWavClip(QByteArrayView wav, QString *error = nullptr);

} // namespace qe
