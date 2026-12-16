// SPDX-License-Identifier: GPL-3.0-or-later
// Builders for synthetic test data: an LZH encoder and a TRC container writer.
// The engine only reads these formats; the tests need to make them. Nothing
// here comes from the original product.
#pragma once

#include "res/Crc32.h"

#include <QByteArray>
#include <QImage>
#include <QList>
#include <QString>

#include <algorithm>
#include <cstdint>
#include <map>
#include <vector>

namespace testutil {

inline void put16(QByteArray &b, quint16 v)
{
    b.append(char(v & 0xFF));
    b.append(char(v >> 8));
}
inline void put32(QByteArray &b, quint32 v)
{
    put16(b, quint16(v & 0xFFFF));
    put16(b, quint16(v >> 16));
}
inline void put32be(QByteArray &b, quint32 v)
{
    b.append(char(v >> 24));
    b.append(char((v >> 16) & 0xFF));
    b.append(char((v >> 8) & 0xFF));
    b.append(char(v & 0xFF));
}

// ---------------------------------------------------------------- LZH encoder

class BitWriter
{
public:
    void put(uint32_t value, int bits)
    {
        for (int i = bits - 1; i >= 0; --i)
            putBit((value >> i) & 1u);
    }
    QByteArray bytes() const
    {
        QByteArray out = m_bytes;
        if (m_used > 0)
            out.append(char(m_cur << (8 - m_used)));
        return out;
    }

private:
    void putBit(uint32_t bit)
    {
        m_cur = uint8_t((m_cur << 1) | bit);
        if (++m_used == 8) {
            m_bytes.append(char(m_cur));
            m_cur = 0;
            m_used = 0;
        }
    }
    QByteArray m_bytes;
    uint8_t m_cur = 0;
    int m_used = 0;
};

// A balanced complete prefix code for k symbols: lengths m or m+1.
inline std::vector<int> balancedLengths(int k)
{
    std::vector<int> lens;
    int m = 0;
    while ((1 << (m + 1)) <= k)
        ++m;
    const int q = k - (1 << m);
    for (int i = 0; i < k; ++i)
        lens.push_back(i < 2 * q ? m + 1 : m);
    return lens;
}

// A skewed complete prefix code: lengths 1, 2, ..., k-1, k-1 (exercises long codes).
inline std::vector<int> skewedLengths(int k)
{
    std::vector<int> lens;
    for (int i = 1; i < k; ++i)
        lens.push_back(i);
    lens.push_back(k - 1);
    return lens;
}

struct Code {
    std::vector<int> lengths; // per symbol of the alphabet, 0 = unused
    std::vector<uint32_t> codes;
    int constant = -1; // >= 0: constant tree, no bits per symbol
};

// Canonical code assignment for the given per-symbol lengths.
inline Code makeCode(std::vector<int> lengths)
{
    Code c;
    c.lengths = std::move(lengths);
    c.codes.assign(c.lengths.size(), 0);
    uint32_t code = 0;
    for (int len = 1; len <= 16; ++len) {
        for (size_t s = 0; s < c.lengths.size(); ++s) {
            if (c.lengths[s] == len)
                c.codes[s] = code++;
        }
        code <<= 1;
    }
    return c;
}

// A code over the `used` symbols of an alphabet of `alphabet` symbols.
inline Code codeFor(const std::vector<int> &used, int alphabet, bool skewed)
{
    if (used.size() == 1) {
        Code c;
        c.lengths.assign(size_t(alphabet), 0);
        c.codes.assign(size_t(alphabet), 0);
        c.constant = used[0];
        return c;
    }
    std::vector<int> sorted = used;
    std::sort(sorted.begin(), sorted.end());
    if (sorted.size() > 17)
        skewed = false; // a skewed code would need codes longer than 16 bits
    const std::vector<int> lens = skewed ? skewedLengths(int(sorted.size())) : balancedLengths(int(sorted.size()));
    std::vector<int> all(size_t(alphabet), 0);
    // Give the short codes to the first symbols in sorted order.
    for (size_t i = 0; i < sorted.size(); ++i)
        all[size_t(sorted[i])] = lens[i];
    return makeCode(all);
}

inline void putSymbol(BitWriter &w, const Code &c, int symbol)
{
    if (c.constant >= 0)
        return;
    w.put(c.codes[size_t(symbol)], c.lengths[size_t(symbol)]);
}

// Write NT/NP style lengths: count (width bits), then each length as 3 bits or
// the unary extension, with the 2-bit zero run after entry `special`.
inline void writeSmallLengths(BitWriter &w, const Code &c, int width, int special)
{
    if (c.constant >= 0) {
        w.put(0, width);
        w.put(uint32_t(c.constant), width);
        return;
    }
    int n = 0;
    for (size_t i = 0; i < c.lengths.size(); ++i) {
        if (c.lengths[i] != 0)
            n = int(i) + 1;
    }
    if (special > 0 && n < special)
        n = special; // the zero-run field is written once `special` entries are out
    w.put(uint32_t(n), width);
    for (int i = 0; i < n; ++i) {
        const int len = c.lengths[size_t(i)];
        if (len < 7) {
            w.put(uint32_t(len), 3);
        } else {
            w.put(7, 3);
            for (int k = 0; k < len - 7; ++k)
                w.put(1, 1);
            w.put(0, 1);
        }
        if (i + 1 == special)
            w.put(0, 2); // no extra zero run
    }
}

struct Token {
    bool match = false;
    int literal = 0;
    int length = 0;
    int dist = 0; // distance - 1, as the stream stores it
};

inline std::vector<Token> tokenize(const QByteArray &data, bool useMatches)
{
    std::vector<Token> out;
    const int n = int(data.size());
    int i = 0;
    while (i < n) {
        int bestLen = 0, bestDist = 0;
        if (useMatches) {
            for (int back = 1; back <= 4096 && back <= i; ++back) {
                int len = 0;
                while (i + len < n && len < 256 && data[i + len] == data[i + len - back])
                    ++len;
                if (len > bestLen) {
                    bestLen = len;
                    bestDist = back - 1;
                }
            }
        }
        if (bestLen >= 3) {
            Token t;
            t.match = true;
            t.length = bestLen;
            t.dist = bestDist;
            out.push_back(t);
            i += bestLen;
        } else {
            Token t;
            t.literal = uchar(data[i]);
            out.push_back(t);
            ++i;
        }
    }
    return out;
}

inline int distanceCode(int dist)
{
    int d = 0;
    while ((1 << d) <= dist)
        ++d;
    return d; // 0 for dist 0, else floor(log2(dist)) + 1
}

// Encode a whole stream: tokens split into blocks of `blockSize` symbols, the
// last one ending with the end-of-stream symbol.
inline QByteArray encodeStream(const std::vector<Token> &tokens, size_t blockSize, bool skewed)
{
    BitWriter w;
    size_t pos = 0;
    bool done = false;
    while (!done) {
        const size_t take = std::min(blockSize, tokens.size() - pos);
        const bool last = pos + take >= tokens.size();
        std::vector<int> litUsed, distUsed;
        std::vector<char> litSeen(511, 0), distSeen(15, 0);
        for (size_t i = pos; i < pos + take; ++i) {
            const Token &t = tokens[i];
            const int sym = t.match ? 253 + t.length : t.literal;
            litSeen[size_t(sym)] = 1;
            if (t.match)
                distSeen[size_t(distanceCode(t.dist))] = 1;
        }
        if (last)
            litSeen[510] = 1;
        if (std::count(litSeen.begin(), litSeen.end(), 1) == 0)
            litSeen[0] = 1;
        for (int s = 0; s < 511; ++s)
            if (litSeen[size_t(s)])
                litUsed.push_back(s);
        for (int s = 0; s < 15; ++s)
            if (distSeen[size_t(s)])
                distUsed.push_back(s);
        if (distUsed.empty())
            distUsed.push_back(0);

        const Code lit = codeFor(litUsed, 511, skewed);
        const Code dist = codeFor(distUsed, 15, skewed);

        // Run-length code the literal/length lengths with the pre-tree symbols.
        struct Run {
            int sym;
            int extra, extraBits;
        };
        std::vector<Run> runs;
        std::vector<int> lens = lit.lengths;
        int n = 0;
        for (size_t i = 0; i < lens.size(); ++i)
            if (lens[i] != 0)
                n = int(i) + 1;
        if (lit.constant >= 0)
            n = 0;
        for (int i = 0; i < n;) {
            if (lens[size_t(i)] == 0) {
                int z = 0;
                while (i + z < n && lens[size_t(i + z)] == 0)
                    ++z;
                if (z >= 20) {
                    z = std::min(z, 20 + 511);
                    runs.push_back({2, z - 20, 9});
                } else if (z >= 3) {
                    z = std::min(z, 18); // symbol 1 codes 3..18 zeros (4 extra bits)
                    runs.push_back({1, z - 3, 4});
                } else {
                    z = 1;
                    runs.push_back({0, 0, 0});
                }
                i += z;
            } else {
                runs.push_back({lens[size_t(i)] + 2, 0, 0});
                ++i;
            }
        }
        std::vector<int> preUsed;
        std::vector<char> preSeen(19, 0);
        for (const Run &r : runs)
            preSeen[size_t(r.sym)] = 1;
        for (int s = 0; s < 19; ++s)
            if (preSeen[size_t(s)])
                preUsed.push_back(s);
        Code pre;
        if (!preUsed.empty())
            pre = codeFor(preUsed, 19, skewed);

        w.put(uint32_t(take + (last ? 1 : 0)), 16);
        if (lit.constant >= 0) {
            // pre-tree is irrelevant: write it as constant, then the constant literal tree
            Code none;
            none.constant = 0;
            writeSmallLengths(w, none, 5, 3);
            w.put(0, 9);
            w.put(uint32_t(lit.constant), 9);
        } else {
            writeSmallLengths(w, pre, 5, 3);
            w.put(uint32_t(n), 9);
            for (const Run &r : runs) {
                putSymbol(w, pre, r.sym);
                if (r.extraBits)
                    w.put(uint32_t(r.extra), r.extraBits);
            }
        }
        writeSmallLengths(w, dist, 5, -1);

        for (size_t i = pos; i < pos + take; ++i) {
            const Token &t = tokens[i];
            if (!t.match) {
                putSymbol(w, lit, t.literal);
            } else {
                putSymbol(w, lit, 253 + t.length);
                const int d = distanceCode(t.dist);
                putSymbol(w, dist, d);
                if (d > 1)
                    w.put(uint32_t(t.dist - (1 << (d - 1))), d - 1);
            }
        }
        if (last)
            putSymbol(w, lit, 510);
        pos += take;
        done = last;
    }
    return w.bytes();
}

// The payload of a method-3 record: "GL" header + bitstream.
inline QByteArray lzhPayload(const QByteArray &data, size_t blockSize = 700, bool useMatches = true, bool skewed = false)
{
    const QByteArray stream = encodeStream(tokenize(data, useMatches), blockSize, skewed);
    QByteArray out("GL", 2);
    put32(out, quint32(data.size()));
    put32(out, quint32(12 + stream.size()));
    put32be(out, quint32(data.size()));
    put32be(out, quint32(stream.size()));
    put32be(out, qe::crc32(data));
    out.append(stream);
    return out;
}

// ----------------------------------------------------------- TRC container writer

struct TrcObject {
    quint16 type = 1;
    QString name;      // empty: use id
    int id = -1;
    QByteArray data;
    int method = 0;    // 0 stored, 3 LZH
};

inline QByteArray buildTrc(const std::vector<TrcObject> &objects)
{
    QByteArray body;
    std::vector<std::pair<quint32, quint32>> offsets;
    for (const TrcObject &o : objects) {
        QByteArray payload = o.method == 3 ? lzhPayload(o.data) : o.data;
        offsets.emplace_back(quint32(body.size()), quint32(o.data.size()));
        body.append("TZ", 2);
        put16(body, o.type);
        put16(body, quint16(o.method));
        put32(body, quint32(o.data.size()));
        put32(body, quint32(18 + payload.size()));
        put32(body, 0);
        body.append(payload);
    }
    QByteArray names, ids;
    std::map<QString, quint16> byName;
    std::map<int, quint16> byId;
    std::vector<std::tuple<QString, quint16, quint16>> nameEntries;
    std::vector<std::tuple<int, quint16, quint16>> idEntries;
    for (size_t i = 0; i < objects.size(); ++i) {
        if (!objects[i].name.isEmpty())
            nameEntries.emplace_back(objects[i].name.toLower(), quint16(i), objects[i].type);
        else
            idEntries.emplace_back(objects[i].id, quint16(i), objects[i].type);
    }
    std::sort(nameEntries.begin(), nameEntries.end());
    std::sort(idEntries.begin(), idEntries.end());
    for (const auto &[n, idx, type] : nameEntries) {
        QByteArray raw = objects[idx].name.toLatin1().left(20);
        raw.append(QByteArray(20 - raw.size(), '\0'));
        names.append(raw);
        put16(names, idx);
        put16(names, type);
    }
    for (const auto &[id, idx, type] : idEntries) {
        put16(ids, quint16(id));
        put16(ids, idx);
        put16(ids, type);
    }
    QByteArray offs;
    for (const auto &[off, size] : offsets) {
        put32(offs, off);
        put32(offs, size);
    }

    QByteArray file("TRC0.0.1", 8);
    file.append(QByteArray(0x50 - 8, '\0'));
    const quint32 dataStart = 0x50;
    const quint32 nameOff = dataStart + quint32(body.size());
    const quint32 idOff = nameOff + quint32(names.size());
    const quint32 offOff = idOff + quint32(ids.size());
    auto set16 = [&](int at, quint16 v) {
        file[at] = char(v & 0xFF);
        file[at + 1] = char(v >> 8);
    };
    auto set32 = [&](int at, quint32 v) {
        set16(at, quint16(v & 0xFFFF));
        set16(at + 2, quint16(v >> 16));
    };
    set16(0x38, quint16(objects.size()));
    set32(0x3A, nameOff);
    set16(0x3E, quint16(names.size()));
    set32(0x40, idOff);
    set16(0x44, quint16(ids.size()));
    set32(0x46, offOff);
    set16(0x4A, quint16(offs.size()));
    set32(0x4C, dataStart);
    file.append(body);
    file.append(names);
    file.append(ids);
    file.append(offs);
    return file;
}

// ------------------------------------------------------------------ DIB writer

// An 8-bit bottom-up DIB (no file header) of an indexed QImage.
inline QByteArray makeDib(const QImage &indexed)
{
    QByteArray b;
    put32(b, 40);
    put32(b, quint32(indexed.width()));
    put32(b, quint32(indexed.height()));
    put16(b, 1);
    put16(b, 8);
    put32(b, 0);
    put32(b, 0);
    put32(b, 0);
    put32(b, 0);
    put32(b, 256);
    put32(b, 0);
    QList<QRgb> table = indexed.colorTable();
    while (table.size() < 256)
        table.append(qRgb(0, 0, 0));
    for (QRgb c : table) {
        b.append(char(qBlue(c)));
        b.append(char(qGreen(c)));
        b.append(char(qRed(c)));
        b.append(char(0));
    }
    const int stride = (indexed.width() + 3) & ~3;
    for (int y = indexed.height() - 1; y >= 0; --y) {
        b.append(reinterpret_cast<const char *>(indexed.constScanLine(y)), indexed.width());
        b.append(QByteArray(stride - indexed.width(), '\0'));
    }
    return b;
}

// A palette-indexed image filled with `fill`, index 0 = magenta, 1 = white, 2 = red,
// 3 = green, 4 = blue.
inline QImage indexedPicture(int w, int h, int fill)
{
    QImage img(w, h, QImage::Format_Indexed8);
    QList<QRgb> table(256, qRgb(0, 0, 0));
    table[0] = qRgb(255, 0, 255);
    table[1] = qRgb(255, 255, 255);
    table[2] = qRgb(255, 0, 0);
    table[3] = qRgb(0, 255, 0);
    table[4] = qRgb(0, 0, 255);
    img.setColorTable(table);
    img.fill(uint(fill));
    return img;
}

// A vertical strip of four frames filled with index 1, 2, 3, 4 (normal, hover, pressed, disabled).
inline QImage stripPicture(int w, int frameH)
{
    QImage img = indexedPicture(w, frameH * 4, 1);
    for (int f = 0; f < 4; ++f)
        for (int y = 0; y < frameH; ++y)
            for (int x = 0; x < w; ++x)
                img.setPixel(x, f * frameH + y, uint(f + 1));
    // The first stored pixel (bottom-left) is the transparency key, as in the art.
    img.setPixel(0, frameH * 4 - 1, 0);
    return img;
}

// PCM16 mono WAVE of `frames` zero samples.
inline QByteArray silentWav(int frames, int rate = 22050)
{
    QByteArray fmt;
    put16(fmt, 1);
    put16(fmt, 1);
    put32(fmt, quint32(rate));
    put32(fmt, quint32(rate * 2));
    put16(fmt, 2);
    put16(fmt, 16);
    QByteArray data(frames * 2, '\0');
    QByteArray body("WAVE", 4);
    body.append("fmt ", 4);
    put32(body, quint32(fmt.size()));
    body.append(fmt);
    body.append("data", 4);
    put32(body, quint32(data.size()));
    body.append(data);
    QByteArray out("RIFF", 4);
    put32(out, quint32(body.size()));
    return out + body;
}

} // namespace testutil
