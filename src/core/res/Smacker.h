// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

#include <array>

namespace qe {

// A Smacker (SMK2 / SMK4) movie: palettised video and up to seven audio tracks (spec 07 §3.2).
// The container and the Huffman-coded block stream follow the public description of the format.
class SmackerFile
{
public:
    struct Audio {
        int rate = 0;
        int channels = 1;
        int bits = 8;
        QByteArray pcm; // little-endian, interleaved, 8-bit unsigned or 16-bit signed
    };

    bool open(const QByteArray &data, QString *error = nullptr);

    int width() const { return m_width; }
    int height() const { return m_height; }
    // Frames to play once (the ring frame is not counted).
    int frameCount() const { return m_frames; }
    double frameMs() const { return m_frameMs; }
    int audioTracks() const { return 7; }

    // Decode the next frame into the indexed picture and update the palette; false at the end.
    bool nextFrame();
    void rewind();
    int frameIndex() const { return m_next - 1; }
    // Row-major 8-bit indices, width() x height().
    const QByteArray &pixels() const { return m_pixels; }
    // RGB entries 0xFFRRGGBB.
    const std::array<quint32, 256> &palette() const { return m_palette; }
    bool paletteChanged() const { return m_paletteChanged; }

    // The whole decoded soundtrack of a track (empty when the track has no audio).
    Audio audio(int track) const;
    bool hasAudio(int track) const { return track >= 0 && track < 7 && m_audioPresent[size_t(track)]; }

private:
    struct Tree; // a decoded 16-bit Huffman tree with its three-entry cache
    struct FrameParts {
        QByteArray palette;
        std::array<QByteArray, 7> audio;
        QByteArray video;
    };
    bool splitFrame(int index, FrameParts *out) const;
    void applyPalette(const QByteArray &chunk);

    QByteArray m_data;
    bool m_v4 = false;
    int m_width = 0, m_height = 0, m_frames = 0, m_total = 0;
    double m_frameMs = 100;
    quint32 m_flags = 0;
    std::array<quint32, 7> m_audioRate{}, m_audioSize{};
    std::array<quint8, 7> m_audioFlags{};
    std::array<bool, 7> m_audioPresent{};
    QVector<quint32> m_frameSize;
    QVector<quint8> m_frameType;
    int m_dataStart = 0;
    QVector<int> m_frameOffset;

    // video trees (mmap, mclr, full, type) as decoded node lists
    struct Node {
        int left = -1, right = -1;
        int value = 0; // leaf: index into `values`
    };
    struct BigTree {
        bool present = false;
        QVector<Node> nodes;
        QVector<int> initial; // values before any cache use
        int last[3] = {-1, -1, -1};
    };
    std::array<BigTree, 4> m_trees;
    mutable std::array<QVector<int>, 4> m_values; // working values (caches change them)

    QByteArray m_pixels;
    std::array<quint32, 256> m_palette{};
    bool m_paletteChanged = false;
    int m_next = 0;
};

} // namespace qe
