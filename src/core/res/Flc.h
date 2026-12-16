// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>

namespace qe {

// Decoder for the Autodesk FLC animations the original ships (spec 01 §5): the
// embedded type-1 objects of anim/fly/penguin/CreatLab and the loose `*.flc`
// files. Frames are decoded one at a time into an 8-bit indexed image that keeps
// the animation's own palette; the pixel values stay palette indices.
class FlcDecoder
{
public:
    // Parse the header. Returns false with *error set when `data` is not an FLC.
    bool load(const QByteArray &data, QString *error = nullptr);

    int width() const { return m_width; }
    int height() const { return m_height; }
    int frameCount() const { return m_frames; }
    // Milliseconds each frame stays on screen (the header's speed field).
    int frameDelayMs() const { return m_delayMs; }

    // Start over: the next nextFrame() decodes frame 0 on a cleared canvas.
    void rewind();
    // Decode the next frame into image(). Returns false when all frames were
    // decoded (atEnd()) or on damaged data (error set).
    bool nextFrame(QString *error = nullptr);
    bool atEnd() const { return m_next >= m_frames; }
    // Index of the frame image() shows, -1 before the first nextFrame().
    int currentFrame() const { return m_next - 1; }
    const QImage &image() const { return m_image; }

private:
    bool decodeChunk(quint16 type, const uchar *p, qsizetype size, QString *error);

    QByteArray m_data;
    int m_width = 0;
    int m_height = 0;
    int m_frames = 0;
    int m_delayMs = 70;
    qsizetype m_firstFrame = 0;
    qsizetype m_pos = 0;
    int m_next = 0;
    QImage m_image;
    QList<QRgb> m_palette;
};

} // namespace qe
