// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/Lzh.h"

#include "res/Crc32.h"

#include <array>
#include <cstdint>
#include <vector>

namespace qe {

namespace {

constexpr int kNC = 511;          // literal/length alphabet; 510 = end of stream
constexpr int kNP = 15;           // distance-code alphabet
constexpr int kNT = 19;           // pre-tree alphabet
constexpr int kWindow = 4096;
constexpr int kEndSymbol = 510;
constexpr int kMaxCodeLength = 16;

struct DecodeError {
    const char *what;
};

[[noreturn]] void fail(const char *what)
{
    throw DecodeError{what};
}

// MSB-first bit reader. Reads zero bits past the end of the input; the decoder
// treats consuming far beyond the end as a truncated stream.
class BitReader
{
public:
    explicit BitReader(QByteArrayView data)
        : m_data(reinterpret_cast<const uint8_t *>(data.data())), m_size(static_cast<size_t>(data.size()))
    {
    }

    // The next n (<= 16) bits, without consuming them.
    uint32_t peek(int n)
    {
        fill(n);
        return static_cast<uint32_t>((m_buf >> (m_bits - n)) & ((1u << n) - 1u));
    }

    void skip(int n)
    {
        fill(n);
        m_bits -= n;
        m_consumed += static_cast<uint64_t>(n);
        // The stream always ends with its end symbol and at most two unused
        // bytes, so reading much further means the data is cut off.
        if (m_consumed > (static_cast<uint64_t>(m_size) + 2) * 8)
            fail("compressed data ends early");
    }

    uint32_t read(int n)
    {
        if (n == 0)
            return 0;
        const uint32_t v = peek(n);
        skip(n);
        return v;
    }

private:
    void fill(int n)
    {
        while (m_bits < n) {
            const uint8_t b = m_pos < m_size ? m_data[m_pos] : 0;
            ++m_pos;
            m_buf = (m_buf << 8) | b;
            m_bits += 8;
        }
    }

    const uint8_t *m_data;
    size_t m_size;
    size_t m_pos = 0;
    uint64_t m_buf = 0;
    int m_bits = 0;
    uint64_t m_consumed = 0;
};

// Canonical Huffman code: shorter codes first, symbols in increasing order
// within a length. A tree can also be the "constant" form: every decode
// returns one symbol and consumes no bits.
class Huffman
{
public:
    void setConstant(int symbol)
    {
        m_constant = symbol;
        m_sorted.clear();
    }

    void build(const uint8_t *lengths, int n)
    {
        m_constant = -1;
        m_count.fill(0);
        uint32_t kraft = 0;
        for (int i = 0; i < n; ++i) {
            const int len = lengths[i];
            if (len == 0)
                continue;
            if (len > kMaxCodeLength)
                fail("code length above 16");
            ++m_count[static_cast<size_t>(len)];
            kraft += 1u << (kMaxCodeLength - len);
        }
        // A set of lengths that is incomplete or over-subscribed is corrupt.
        if (kraft != (1u << kMaxCodeLength))
            fail("invalid Huffman code lengths");
        std::array<int, kMaxCodeLength + 2> offsets{};
        for (int len = 1; len <= kMaxCodeLength; ++len)
            offsets[static_cast<size_t>(len) + 1] = offsets[static_cast<size_t>(len)] + m_count[static_cast<size_t>(len)];
        m_sorted.assign(static_cast<size_t>(offsets[kMaxCodeLength + 1]), 0);
        for (int i = 0; i < n; ++i) {
            if (lengths[i] != 0)
                m_sorted[static_cast<size_t>(offsets[lengths[i]]++)] = static_cast<uint16_t>(i);
        }
    }

    int decode(BitReader &bits) const
    {
        if (m_constant >= 0)
            return m_constant;
        const uint32_t window = bits.peek(kMaxCodeLength);
        int code = 0;   // bits read so far
        int first = 0;  // first code of the current length
        int index = 0;  // index of the first symbol of the current length
        for (int len = 1; len <= kMaxCodeLength; ++len) {
            code |= static_cast<int>((window >> (kMaxCodeLength - len)) & 1u);
            const int count = m_count[static_cast<size_t>(len)];
            if (code - count < first) {
                bits.skip(len);
                return m_sorted[static_cast<size_t>(index + (code - first))];
            }
            index += count;
            first = (first + count) << 1;
            code <<= 1;
        }
        fail("invalid Huffman code");
    }

private:
    int m_constant = -1;
    std::array<int, kMaxCodeLength + 1> m_count{};
    std::vector<uint16_t> m_sorted;
};

// The pre-tree (NT entries, special index 3) and the distance tree (NP entries,
// no special index): `count` lengths of 3 bits each, extended in unary.
void readSmallLengths(BitReader &bits, Huffman &tree, int entries, int countWidth, int specialIndex)
{
    std::array<uint8_t, kNC> lengths{};
    const int n = static_cast<int>(bits.read(countWidth));
    if (n == 0) {
        tree.setConstant(static_cast<int>(bits.read(countWidth)));
        return;
    }
    if (n > entries)
        fail("too many code lengths");
    int i = 0;
    while (i < n) {
        const uint32_t window = bits.peek(16);
        int len = static_cast<int>(window >> 13);
        if (len == 7) {
            uint32_t mask = 1u << 12;
            while ((window & mask) != 0 && mask != 0) {
                mask >>= 1;
                ++len;
            }
        }
        bits.skip(len < 7 ? 3 : len - 3);
        if (len > kMaxCodeLength)
            fail("code length above 16");
        lengths[static_cast<size_t>(i++)] = static_cast<uint8_t>(len);
        if (i == specialIndex) {
            int zeros = static_cast<int>(bits.read(2));
            while (zeros-- > 0 && i < entries)
                lengths[static_cast<size_t>(i++)] = 0;
        }
    }
    tree.build(lengths.data(), entries);
}

void readLiteralLengths(BitReader &bits, Huffman &tree, const Huffman &pre)
{
    std::array<uint8_t, kNC> lengths{};
    const int n = static_cast<int>(bits.read(9));
    if (n == 0) {
        tree.setConstant(static_cast<int>(bits.read(9)));
        return;
    }
    if (n > kNC)
        fail("too many code lengths");
    int i = 0;
    while (i < n) {
        const int c = pre.decode(bits);
        if (c <= 2) {
            int zeros = 1;
            if (c == 1)
                zeros = static_cast<int>(bits.read(4)) + 3;
            else if (c == 2)
                zeros = static_cast<int>(bits.read(9)) + 20;
            while (zeros-- > 0 && i < kNC)
                lengths[static_cast<size_t>(i++)] = 0;
        } else {
            lengths[static_cast<size_t>(i++)] = static_cast<uint8_t>(c - 2);
        }
    }
    tree.build(lengths.data(), kNC);
}

QByteArray decodeStream(QByteArrayView stream, quint32 expectedSize)
{
    BitReader bits(stream);
    QByteArray out;
    out.reserve(static_cast<qsizetype>(expectedSize));

    std::array<uint8_t, kWindow> window{};
    int pos = 0;
    Huffman pre;
    Huffman literals;
    Huffman distances;
    uint32_t blockLeft = 0;

    auto putByte = [&](uint8_t b) {
        if (static_cast<quint32>(out.size()) >= expectedSize)
            fail("output longer than declared");
        window[static_cast<size_t>(pos)] = b;
        pos = (pos + 1) & (kWindow - 1);
        out.append(static_cast<char>(b));
    };

    for (;;) {
        if (blockLeft == 0) {
            blockLeft = bits.read(16);
            if (blockLeft == 0)
                fail("empty block");
            readSmallLengths(bits, pre, kNT, 5, 3);
            readLiteralLengths(bits, literals, pre);
            readSmallLengths(bits, distances, kNP, 5, -1);
        }
        --blockLeft;

        const int c = literals.decode(bits);
        if (c < 256) {
            putByte(static_cast<uint8_t>(c));
            continue;
        }
        if (c == kEndSymbol)
            break;
        const int length = c - 253;
        const int d = distances.decode(bits);
        const int dist = d == 0 ? 0 : (1 << (d - 1)) + static_cast<int>(bits.read(d - 1));
        if (dist >= kWindow)
            fail("match distance beyond the window");
        int src = (pos - dist - 1) & (kWindow - 1);
        for (int k = 0; k < length; ++k) {
            putByte(window[static_cast<size_t>(src)]);
            src = (src + 1) & (kWindow - 1);
        }
    }
    return out;
}

quint32 beU32(const char *p)
{
    const auto *u = reinterpret_cast<const uint8_t *>(p);
    return (quint32(u[0]) << 24) | (quint32(u[1]) << 16) | (quint32(u[2]) << 8) | quint32(u[3]);
}

} // namespace

QByteArray lzhDecompress(QByteArrayView payload, quint32 expectedSize, QString *error)
{
    auto reject = [&](const QString &why) {
        if (error)
            *error = why;
        return QByteArray();
    };

    constexpr qsizetype kHeader = 22;
    if (payload.size() < kHeader || payload[0] != 'G' || payload[1] != 'L')
        return reject(QStringLiteral("no GL header"));
    const quint32 compressedSize = beU32(payload.constData() + 14);
    const quint32 declaredCrc = beU32(payload.constData() + 18);
    const qsizetype available = payload.size() - kHeader;
    const qsizetype streamSize = qMin<qsizetype>(compressedSize, available);

    QByteArray out;
    try {
        out = decodeStream(payload.sliced(kHeader, streamSize), expectedSize);
    } catch (const DecodeError &e) {
        return reject(QString::fromLatin1(e.what));
    }
    if (static_cast<quint32>(out.size()) != expectedSize)
        return reject(QStringLiteral("decompressed %1 bytes, expected %2").arg(out.size()).arg(expectedSize));
    if (crc32(out) != declaredCrc)
        return reject(QStringLiteral("CRC-32 mismatch"));
    return out;
}

} // namespace qe
