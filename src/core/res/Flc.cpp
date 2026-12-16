// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/Flc.h"

#include <cstring>

namespace qe {

namespace {

constexpr quint16 kFlcMagic = 0xAF12;
constexpr quint16 kFliMagic = 0xAF11;
constexpr quint16 kFrameMagic = 0xF1FA;
constexpr qsizetype kHeaderSize = 128;

quint16 u16(const uchar *p) { return quint16(p[0] | (p[1] << 8)); }
quint32 u32(const uchar *p) { return quint32(p[0]) | (quint32(p[1]) << 8) | (quint32(p[2]) << 16) | (quint32(p[3]) << 24); }

} // namespace

bool FlcDecoder::load(const QByteArray &data, QString *error)
{
    auto fail = [&](const QString &why) {
        if (error)
            *error = why;
        return false;
    };
    if (data.size() < kHeaderSize)
        return fail(QStringLiteral("FLC is shorter than its header"));
    const auto *h = reinterpret_cast<const uchar *>(data.constData());
    const quint16 magic = u16(h + 4);
    if (magic != kFlcMagic && magic != kFliMagic)
        return fail(QStringLiteral("not an FLC (magic %1)").arg(magic, 4, 16));
    m_data = data;
    m_frames = u16(h + 6);
    m_width = u16(h + 8);
    m_height = u16(h + 10);
    if (u16(h + 12) != 8)
        return fail(QStringLiteral("FLC depth %1 is not 8").arg(u16(h + 12)));
    if (m_width == 0 || m_height == 0)
        return fail(QStringLiteral("FLC has no size"));
    const quint32 speed = u32(h + 16);
    m_delayMs = magic == kFlcMagic ? int(speed) : int(speed * 1000 / 70);
    if (m_delayMs <= 0)
        m_delayMs = 70;
    m_firstFrame = kHeaderSize;
    rewind();
    return true;
}

void FlcDecoder::rewind()
{
    m_pos = m_firstFrame;
    m_next = 0;
    m_image = QImage(m_width, m_height, QImage::Format_Indexed8);
    m_image.fill(0);
    m_palette = QList<QRgb>(256, qRgb(0, 0, 0));
    m_image.setColorTable(m_palette);
}

bool FlcDecoder::nextFrame(QString *error)
{
    auto fail = [&](const QString &why) {
        if (error)
            *error = why;
        return false;
    };
    if (atEnd())
        return false;

    // Skip chunks that are not frames (for example the 0xF100 prefix chunk).
    for (;;) {
        if (m_pos + 16 > m_data.size())
            return fail(QStringLiteral("FLC ends before frame %1").arg(m_next));
        const auto *f = reinterpret_cast<const uchar *>(m_data.constData()) + m_pos;
        const quint32 size = u32(f);
        const quint16 type = u16(f + 4);
        if (size < 16 || m_pos + qsizetype(size) > m_data.size())
            return fail(QStringLiteral("FLC frame %1 has a bad size").arg(m_next));
        if (type != kFrameMagic) {
            m_pos += size;
            continue;
        }
        const quint16 chunks = u16(f + 6);
        qsizetype at = 16;
        for (quint16 c = 0; c < chunks; ++c) {
            if (at + 6 > qsizetype(size))
                return fail(QStringLiteral("FLC frame %1 is cut short").arg(m_next));
            const quint32 csize = u32(f + at);
            const quint16 ctype = u16(f + at + 4);
            if (ctype == 16) {
                // The original's encoder under-states the size of a raw-copy chunk
                // (spec 01 §5): the pixels follow the 6-byte header whatever the size
                // field says, and the chunk is the last of its frame.
                if (!decodeChunk(ctype, f + at + 6, qsizetype(size) - at - 6, error))
                    return false;
                break;
            }
            if (csize < 6 || at + qsizetype(csize) > qsizetype(size))
                return fail(QStringLiteral("FLC frame %1 has a bad chunk").arg(m_next));
            if (!decodeChunk(ctype, f + at + 6, qsizetype(csize) - 6, error))
                return false;
            at += qsizetype(csize);
        }
        m_pos += size;
        break;
    }
    ++m_next;
    return true;
}

bool FlcDecoder::decodeChunk(quint16 type, const uchar *p, qsizetype size, QString *error)
{
    auto fail = [&](const char *why) {
        if (error)
            *error = QStringLiteral("FLC frame %1, chunk %2: %3").arg(m_next).arg(type).arg(QLatin1String(why));
        return false;
    };
    const uchar *end = p + size;
    auto need = [&](qsizetype n) { return end - p >= n; };
    const int w = m_width;
    const int h = m_height;

    switch (type) {
    case 4:   // COLOR_256
    case 11: { // COLOR_64
        if (!need(2))
            return fail("short palette chunk");
        int packets = u16(p);
        p += 2;
        int index = 0;
        while (packets-- > 0) {
            if (!need(2))
                return fail("short palette packet");
            index += p[0];
            int count = p[1];
            p += 2;
            if (count == 0)
                count = 256;
            if (!need(count * 3) || index + count > 256)
                return fail("palette packet is out of range");
            for (int i = 0; i < count; ++i, p += 3) {
                int r = p[0], g = p[1], b = p[2];
                if (type == 11) {
                    r <<= 2;
                    g <<= 2;
                    b <<= 2;
                }
                m_palette[index + i] = qRgb(r, g, b);
            }
            index += count;
        }
        m_image.setColorTable(m_palette);
        return true;
    }
    case 7: { // DELTA_FLC: word-oriented line deltas
        if (!need(2))
            return fail("short delta chunk");
        int lines = u16(p);
        p += 2;
        int y = 0;
        while (lines > 0) {
            if (!need(2))
                return fail("short delta line");
            const quint16 op = u16(p);
            p += 2;
            const quint16 top = op & 0xC000;
            if (top == 0xC000) {
                y += -qint16(op); // skip lines
            } else if (top == 0x8000) {
                if (y < 0 || y >= h)
                    return fail("delta line out of range");
                m_image.scanLine(y)[w - 1] = uchar(op & 0xFF); // last pixel of an odd-width line
            } else if (top == 0) {
                if (y < 0 || y >= h)
                    return fail("delta line out of range");
                uchar *row = m_image.scanLine(y);
                int x = 0;
                for (int packets = op; packets > 0; --packets) {
                    if (!need(2))
                        return fail("short delta packet");
                    x += p[0];
                    const int count = qint8(p[1]);
                    p += 2;
                    // With an odd width a packet can end one pixel past the row edge
                    // (spec 01 §5): write what fits and drop the excess byte.
                    if (count >= 0) {
                        if (!need(count * 2) || x > w)
                            return fail("delta copy is out of range");
                        memcpy(row + x, p, size_t(qMin(count * 2, w - x)));
                        p += count * 2;
                        x += count * 2;
                    } else {
                        if (!need(2) || x > w)
                            return fail("delta fill is out of range");
                        for (int i = 0; i < -count; ++i) {
                            if (x < w)
                                row[x] = p[0];
                            if (x + 1 < w)
                                row[x + 1] = p[1];
                            x += 2;
                        }
                        p += 2;
                    }
                }
                ++y;
                --lines;
            } else {
                return fail("undefined delta opcode");
            }
        }
        return true;
    }
    case 12: { // DELTA_FLI: byte-oriented line deltas
        if (!need(4))
            return fail("short FLI delta chunk");
        int y = u16(p);
        int lines = u16(p + 2);
        p += 4;
        while (lines-- > 0) {
            if (!need(1) || y >= h)
                return fail("FLI delta line out of range");
            uchar *row = m_image.scanLine(y++);
            int packets = *p++;
            int x = 0;
            while (packets-- > 0) {
                if (!need(2))
                    return fail("short FLI delta packet");
                x += p[0];
                const int count = qint8(p[1]);
                p += 2;
                if (count >= 0) {
                    if (!need(count) || x + count > w)
                        return fail("FLI copy is out of range");
                    memcpy(row + x, p, size_t(count));
                    p += count;
                    x += count;
                } else {
                    if (!need(1) || x + -count > w)
                        return fail("FLI fill is out of range");
                    memset(row + x, p[0], size_t(-count));
                    ++p;
                    x += -count;
                }
            }
        }
        return true;
    }
    case 13: // BLACK
        m_image.fill(0);
        return true;
    case 15: { // BYTE_RUN
        for (int y = 0; y < h; ++y) {
            if (!need(1))
                return fail("short byte-run line");
            ++p; // packet count: unreliable, the line ends at its width
            uchar *row = m_image.scanLine(y);
            int x = 0;
            while (x < w) {
                if (!need(1))
                    return fail("short byte-run packet");
                const int count = qint8(*p++);
                if (count < 0) {
                    if (!need(-count) || x + -count > w)
                        return fail("byte-run copy is out of range");
                    memcpy(row + x, p, size_t(-count));
                    p += -count;
                    x += -count;
                } else {
                    if (!need(1) || x + count > w || count == 0)
                        return fail("byte-run fill is out of range");
                    memset(row + x, *p++, size_t(count));
                    x += count;
                }
            }
        }
        return true;
    }
    case 16: // FLI_COPY; `size` is what is left of the frame (see nextFrame)
        if (!need(qsizetype(w) * h))
            return fail("short raw frame");
        for (int y = 0; y < h; ++y)
            memcpy(m_image.scanLine(y), p + qsizetype(y) * w, size_t(w));
        return true;
    case 18: // PSTAMP: thumbnail, ignored
    case 8:
    case 9:
    case 5: // other legacy chunks that carry no pixels the engine needs
        return true;
    default:
        return fail("unknown chunk type");
    }
}

} // namespace qe
