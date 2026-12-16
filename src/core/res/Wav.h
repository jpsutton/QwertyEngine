// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QString>

namespace qe {

// The parts of a RIFF WAVE file the engine needs (spec 01 §6.4).
struct WavInfo {
    quint16 format = 0;        // 0x0001 PCM, 0x0011 IMA ADPCM, 0x0055 MPEG Layer 3
    quint16 channels = 0;
    quint32 sampleRate = 0;
    quint16 blockAlign = 0;
    quint16 bitsPerSample = 0;
    qsizetype dataOffset = 0;  // start of the `data` chunk's bytes within the file
    qsizetype dataSize = 0;
};

// Parse the RIFF header, the `fmt ` chunk and locate `data`. Returns false with
// *error set when the file is not a WAVE or lacks either chunk.
bool parseWav(QByteArrayView file, WavInfo *info, QString *error = nullptr);

} // namespace qe
