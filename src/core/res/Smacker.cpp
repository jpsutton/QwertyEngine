// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/Smacker.h"

#include <algorithm>
#include <cstring>

namespace qe {

namespace {

// Smacker bit streams are read least significant bit first.
class BitReader
{
public:
    BitReader(const uchar *data, int size) : m_data(data), m_bits(qint64(size) * 8) {}
    int bit()
    {
        if (m_pos >= m_bits) {
            m_overrun = true;
            return 0;
        }
        const int b = (m_data[m_pos >> 3] >> (m_pos & 7)) & 1;
        ++m_pos;
        return b;
    }
    int bits(int n)
    {
        int v = 0;
        for (int i = 0; i < n; ++i)
            v |= bit() << i;
        return v;
    }
    bool overrun() const { return m_overrun; }

private:
    const uchar *m_data;
    qint64 m_bits, m_pos = 0;
    bool m_overrun = false;
};

struct SmallNode {
    int left = -1, right = -1;
    int value = 0;
};

// A Huffman tree of byte values: bit 0 goes left, bit 1 right (the first subtree is the 0 branch).
struct SmallTree {
    QVector<SmallNode> nodes;
    bool ok = true;

    int build(BitReader &br, int depth)
    {
        if (depth > 64 || nodes.size() > 1024) {
            ok = false;
            return 0;
        }
        const int idx = int(nodes.size());
        nodes.push_back({});
        if (!br.bit()) {
            nodes[idx].value = br.bits(8);
        } else {
            const int l = build(br, depth + 1);
            const int r = build(br, depth + 1);
            nodes[idx].left = l;
            nodes[idx].right = r;
        }
        return idx;
    }
    int decode(BitReader &br) const
    {
        if (nodes.isEmpty())
            return 0;
        int n = 0;
        while (nodes[n].left >= 0)
            n = br.bit() ? nodes[n].right : nodes[n].left;
        return nodes[n].value;
    }
};

const int kBlockRuns[64] = {1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
                            23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
                            45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 128, 256, 512, 1024, 2048};

quint32 u32(const QByteArray &d, int off)
{
    return quint32(uchar(d[off])) | quint32(uchar(d[off + 1])) << 8 | quint32(uchar(d[off + 2])) << 16 | quint32(uchar(d[off + 3])) << 24;
}

} // namespace

bool SmackerFile::open(const QByteArray &data, QString *error)
{
    auto fail = [&](const QString &m) {
        if (error)
            *error = m;
        return false;
    };
    m_data = data;
    if (data.size() < 104 || (data.left(4) != "SMK2" && data.left(4) != "SMK4"))
        return fail(QStringLiteral("not a Smacker file"));
    m_v4 = data.left(4) == "SMK4";
    m_width = int(u32(data, 4));
    m_height = int(u32(data, 8));
    m_frames = int(u32(data, 12));
    const qint32 rate = qint32(u32(data, 16));
    m_flags = u32(data, 20);
    if (m_width <= 0 || m_height <= 0 || m_width > 4096 || m_height > 4096 || m_frames <= 0 || m_frames > 200000)
        return fail(QStringLiteral("bad Smacker header"));
    m_frameMs = rate > 0 ? double(rate) : rate < 0 ? double(-rate) / 100.0 : 100.0;
    for (int i = 0; i < 7; ++i) {
        m_audioSize[size_t(i)] = u32(data, 24 + 4 * i);
        const quint32 r = u32(data, 72 + 4 * i);
        m_audioRate[size_t(i)] = r & 0xFFFFFF;
        m_audioFlags[size_t(i)] = quint8(r >> 24);
        m_audioPresent[size_t(i)] = (r & 0xFFFFFF) != 0 && (r >> 24 & 0x40);
    }
    const int treeSize = int(u32(data, 52));
    m_total = m_frames + ((m_flags & 1) ? 1 : 0);
    int pos = 104;
    if (data.size() < pos + m_total * 5 + treeSize)
        return fail(QStringLiteral("Smacker file is cut short"));
    m_frameSize.resize(m_total);
    m_frameType.resize(m_total);
    for (int i = 0; i < m_total; ++i)
        m_frameSize[i] = u32(data, pos + 4 * i) & ~3u;
    pos += 4 * m_total;
    for (int i = 0; i < m_total; ++i)
        m_frameType[i] = quint8(data[pos + i]);
    pos += m_total;

    // The four video trees: mmap, mclr, full, type.
    BitReader br(reinterpret_cast<const uchar *>(data.constData()) + pos, treeSize);
    for (int t = 0; t < 4; ++t) {
        BigTree &bt = m_trees[size_t(t)];
        bt = BigTree();
        if (!br.bit())
            continue; // tree not present
        bt.present = true;
        // Each of the two byte trees has its own presence bit and a closing 0 bit; an absent
        // tree always decodes to 0 without using bits.
        SmallTree lo, hi;
        if (br.bit()) {
            lo.build(br, 0);
            br.bit();
        }
        if (br.bit()) {
            hi.build(br, 0);
            br.bit();
        }
        if (!lo.ok || !hi.ok)
            return fail(QStringLiteral("bad Smacker tree"));
        int esc[3];
        for (int &e : esc) {
            const int a = br.bits(8);
            e = a | (br.bits(8) << 8);
        }
        // The big tree: leaves hold 16-bit values made of one byte from each small tree.
        struct Builder {
            BitReader &br;
            const SmallTree &lo, &hi;
            const int *esc;
            BigTree &bt;
            bool ok = true;
            int build(int depth)
            {
                if (depth > 256 || bt.nodes.size() > 70000) {
                    ok = false;
                    return 0;
                }
                const int idx = int(bt.nodes.size());
                bt.nodes.push_back({});
                if (!br.bit()) {
                    int val = lo.decode(br) | (hi.decode(br) << 8);
                    const int slot = int(bt.initial.size());
                    for (int k = 0; k < 3; ++k) {
                        if (val == esc[k]) {
                            bt.last[k] = slot;
                            val = 0;
                            break;
                        }
                    }
                    bt.nodes[idx].value = slot;
                    bt.initial.push_back(val);
                } else {
                    const int l = build(depth + 1);
                    const int r = build(depth + 1);
                    bt.nodes[idx].left = l;
                    bt.nodes[idx].right = r;
                }
                return idx;
            }
        } builder{br, lo, hi, esc, bt};
        builder.build(0);
        br.bit();
        if (!builder.ok || br.overrun())
            return fail(QStringLiteral("bad Smacker tree"));
        for (int k = 0; k < 3; ++k) {
            if (bt.last[k] < 0) {
                bt.last[k] = int(bt.initial.size());
                bt.initial.push_back(0);
            }
        }
    }
    pos += treeSize;
    m_dataStart = pos;
    m_frameOffset.resize(m_total);
    quint64 off = quint64(pos);
    for (int i = 0; i < m_total; ++i) {
        m_frameOffset[i] = int(off);
        off += m_frameSize[i];
    }
    if (off > quint64(data.size()))
        return fail(QStringLiteral("Smacker file is cut short"));
    m_pixels = QByteArray(m_width * m_height, '\0');
    m_palette.fill(0xFF000000u);
    m_next = 0;
    return true;
}

void SmackerFile::rewind()
{
    m_next = 0;
    m_pixels.fill('\0');
    m_palette.fill(0xFF000000u);
}

bool SmackerFile::splitFrame(int index, FrameParts *out) const
{
    int pos = m_frameOffset[index];
    const int end = pos + int(m_frameSize[index]);
    const quint8 type = m_frameType[index];
    if (type & 1) {
        if (pos >= end)
            return false;
        const int palSize = uchar(m_data[pos]) * 4;
        if (palSize < 1 || pos + palSize > end)
            return false;
        out->palette = m_data.mid(pos + 1, palSize - 1);
        pos += palSize;
    }
    for (int t = 0; t < 7; ++t) {
        if (!(type & (2 << t)))
            continue;
        if (pos + 4 > end)
            return false;
        const int sz = int(u32(m_data, pos));
        if (sz < 4 || pos + sz > end)
            return false;
        out->audio[size_t(t)] = m_data.mid(pos + 4, sz - 4);
        pos += sz;
    }
    out->video = m_data.mid(pos, end - pos);
    return true;
}

void SmackerFile::applyPalette(const QByteArray &chunk)
{
    static quint8 map[64];
    static bool init = false;
    if (!init) {
        for (int i = 0; i < 64; ++i)
            map[i] = quint8(i * 4 + (i >> 4));
        init = true;
    }
    const std::array<quint32, 256> old = m_palette;
    int i = 0, p = 0;
    const int n = int(chunk.size());
    auto byteAt = [&](int k) { return k < n ? uchar(chunk[k]) : 0; };
    while (i < 256 && p < n) {
        const int t = byteAt(p++);
        if (t & 0x80) {
            // keep (t & 0x7F) + 1 entries
            i += (t & 0x7F) + 1;
        } else if (t & 0x40) {
            // copy (t & 0x3F) + 1 entries from the old palette starting at the next byte
            const int s = byteAt(p++);
            const int count = (t & 0x3F) + 1;
            for (int k = 0; k < count && i < 256; ++k, ++i)
                m_palette[size_t(i)] = old[size_t((s + k) & 255)];
        } else {
            const int r = map[t & 0x3F];
            const int g = map[byteAt(p++) & 0x3F];
            const int b = map[byteAt(p++) & 0x3F];
            m_palette[size_t(i++)] = 0xFF000000u | quint32(r) << 16 | quint32(g) << 8 | quint32(b);
        }
    }
    m_paletteChanged = true;
}

bool SmackerFile::nextFrame()
{
    if (m_next >= m_frames)
        return false;
    FrameParts fp;
    const int index = m_next++;
    m_paletteChanged = false;
    if (!splitFrame(index, &fp))
        return true; // a damaged frame leaves the picture as it was
    if (!fp.palette.isEmpty())
        applyPalette(fp.palette);

    // Reset the caches of the four trees.
    for (int t = 0; t < 4; ++t) {
        const BigTree &bt = m_trees[size_t(t)];
        m_values[size_t(t)] = bt.initial;
        if (bt.present)
            for (int k = 0; k < 3; ++k)
                m_values[size_t(t)][bt.last[k]] = 0;
    }
    BitReader br(reinterpret_cast<const uchar *>(fp.video.constData()), int(fp.video.size()));
    auto code = [&](int t) {
        const BigTree &bt = m_trees[size_t(t)];
        if (!bt.present || bt.nodes.isEmpty())
            return 0;
        QVector<int> &vals = m_values[size_t(t)];
        int n = 0;
        while (bt.nodes[n].left >= 0)
            n = br.bit() ? bt.nodes[n].right : bt.nodes[n].left;
        const int v = vals[bt.nodes[n].value];
        if (v != vals[bt.last[0]]) {
            vals[bt.last[2]] = vals[bt.last[1]];
            vals[bt.last[1]] = vals[bt.last[0]];
            vals[bt.last[0]] = v;
        }
        return v;
    };
    enum { Mmap = 0, Mclr = 1, Full = 2, Type = 3 };
    const int bw = m_width >> 2, bh = m_height >> 2;
    const int blocks = bw * bh;
    uchar *pix = reinterpret_cast<uchar *>(m_pixels.data());
    const int stride = m_width;
    int blk = 0;
    while (blk < blocks && !br.overrun()) {
        const int type = code(Type);
        int run = kBlockRuns[(type >> 2) & 0x3F];
        switch (type & 3) {
        case 0: // mono
            while (run-- && blk < blocks) {
                const int clr = code(Mclr);
                int map = code(Mmap);
                uchar *out = pix + 4 * (blk / bw) * stride + 4 * (blk % bw);
                const uchar hi = uchar(clr >> 8), lo = uchar(clr & 0xFF);
                for (int row = 0; row < 4; ++row) {
                    out[0] = (map & 1) ? hi : lo;
                    out[1] = (map & 2) ? hi : lo;
                    out[2] = (map & 4) ? hi : lo;
                    out[3] = (map & 8) ? hi : lo;
                    map >>= 4;
                    out += stride;
                }
                ++blk;
            }
            break;
        case 1: { // full
            int mode = 0;
            if (m_v4) {
                if (br.bit())
                    mode = 1;
                else if (br.bit())
                    mode = 2;
            }
            while (run-- && blk < blocks) {
                uchar *out = pix + 4 * (blk / bw) * stride + 4 * (blk % bw);
                if (mode == 0) {
                    for (int row = 0; row < 4; ++row) {
                        int p = code(Full);
                        out[2] = uchar(p & 0xFF);
                        out[3] = uchar(p >> 8);
                        p = code(Full);
                        out[0] = uchar(p & 0xFF);
                        out[1] = uchar(p >> 8);
                        out += stride;
                    }
                } else if (mode == 1) {
                    for (int half = 0; half < 2; ++half) {
                        const int p = code(Full);
                        for (int row = 0; row < 2; ++row) {
                            out[0] = out[1] = uchar(p & 0xFF);
                            out[2] = out[3] = uchar(p >> 8);
                            out += stride;
                        }
                    }
                } else {
                    for (int half = 0; half < 2; ++half) {
                        const int p2 = code(Full);
                        const int p1 = code(Full);
                        for (int row = 0; row < 2; ++row) {
                            out[0] = uchar(p1 & 0xFF);
                            out[1] = uchar(p1 >> 8);
                            out[2] = uchar(p2 & 0xFF);
                            out[3] = uchar(p2 >> 8);
                            out += stride;
                        }
                    }
                }
                ++blk;
            }
            break;
        }
        case 2: // skip
            while (run-- && blk < blocks)
                ++blk;
            break;
        case 3: { // fill
            const uchar colour = uchar(type >> 8);
            while (run-- && blk < blocks) {
                uchar *out = pix + 4 * (blk / bw) * stride + 4 * (blk % bw);
                for (int row = 0; row < 4; ++row) {
                    std::memset(out, colour, 4);
                    out += stride;
                }
                ++blk;
            }
            break;
        }
        }
    }
    return true;
}

SmackerFile::Audio SmackerFile::audio(int track) const
{
    Audio a;
    if (!hasAudio(track))
        return a;
    const quint8 flags = m_audioFlags[size_t(track)];
    a.rate = int(m_audioRate[size_t(track)]);
    a.channels = (flags & 0x10) ? 2 : 1;
    a.bits = (flags & 0x20) ? 16 : 8;
    const bool packed = flags & 0x80;
    for (int i = 0; i < m_total; ++i) {
        FrameParts fp;
        if (!splitFrame(i, &fp))
            continue;
        const QByteArray &chunk = fp.audio[size_t(track)];
        if (chunk.isEmpty())
            continue;
        if (!packed) {
            a.pcm += chunk;
            continue;
        }
        if (chunk.size() < 4)
            continue;
        const int unp = int(u32(chunk, 0));
        BitReader br(reinterpret_cast<const uchar *>(chunk.constData()) + 4, int(chunk.size()) - 4);
        if (!br.bit() || unp <= 0 || unp > (1 << 26))
            continue;
        const int stereo = br.bit();
        const int bits16 = br.bit();
        const int treeCount = 1 << (bits16 + stereo);
        std::array<SmallTree, 4> trees;
        for (int t = 0; t < treeCount; ++t) {
            if (br.bit()) {
                trees[size_t(t)].build(br, 0);
                br.bit();
            } else {
                trees[size_t(t)].nodes.push_back({}); // a single zero value
            }
        }
        QByteArray out;
        out.reserve(unp);
        auto put16 = [&](int v) {
            const qint16 s = qint16(std::clamp(v, -32768, 32767));
            out.append(char(s & 0xFF));
            out.append(char((s >> 8) & 0xFF));
        };
        if (bits16) {
            int pred[2] = {0, 0};
            for (int k = stereo; k >= 0; --k) {
                const int v = br.bits(16);
                pred[k] = qint16(((v & 0xFF) << 8) | (v >> 8)); // stored high byte first
            }
            for (int k = 0; k <= stereo; ++k)
                put16(pred[k]);
            for (int i2 = stereo + 1; i2 < unp / 2 && !br.overrun(); ++i2) {
                const int ch = (i2 & stereo) ? 1 : 0;
                int val = trees[size_t(ch * 2)].decode(br);
                val |= trees[size_t(ch * 2 + 1)].decode(br) << 8;
                pred[ch] += qint16(val);
                put16(pred[ch]);
            }
        } else {
            int pred[2] = {0, 0};
            for (int k = stereo; k >= 0; --k)
                pred[k] = br.bits(8);
            for (int k = 0; k <= stereo; ++k)
                out.append(char(pred[k]));
            for (int i2 = stereo + 1; i2 < unp && !br.overrun(); ++i2) {
                const int ch = (i2 & stereo) ? 1 : 0;
                pred[ch] += qint8(trees[size_t(ch)].decode(br));
                out.append(char(std::clamp(pred[ch], 0, 255)));
            }
        }
        a.pcm += out;
    }
    return a;
}

} // namespace qe
