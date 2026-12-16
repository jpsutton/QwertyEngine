// SPDX-License-Identifier: GPL-3.0-or-later
#include "res/Smacker.h"

#include <QTest>

using namespace qe;

namespace {

// A little bit writer (least significant bit first), like the format's.
struct Bits {
    QByteArray bytes;
    int pos = 0;
    void put(int value, int n)
    {
        for (int i = 0; i < n; ++i) {
            if (pos % 8 == 0)
                bytes.append('\0');
            if ((value >> i) & 1)
                bytes[pos / 8] = char(uchar(bytes[pos / 8]) | (1 << (pos % 8)));
            ++pos;
        }
    }
};

void le32(QByteArray &b, quint32 v)
{
    for (int i = 0; i < 4; ++i)
        b.append(char((v >> (8 * i)) & 0xFF));
}

// A two-frame 8x8 movie: every frame is one FILL run of colour index 9 (the type tree has a single
// leaf, so decoding a block type takes no bits); frame 0 carries a palette chunk and a raw audio chunk.
QByteArray makeMovie(const QByteArray &pcm)
{
    // The four trees: mmap, mclr and full absent, type = one leaf 0x090F (FILL, run of 4 blocks, colour 9).
    Bits tree;
    tree.put(0, 1);
    tree.put(0, 1);
    tree.put(0, 1);
    tree.put(1, 1);        // the type tree is present
    tree.put(1, 1);        // the low byte tree is present
    tree.put(0, 1);        // its root is a leaf ...
    tree.put(0x0F, 8);     // ... with the value 0x0F
    tree.put(0, 1);        // closing bit
    tree.put(1, 1);        // the high byte tree is present
    tree.put(0, 1);        // its root is a leaf ...
    tree.put(0x09, 8);     // ... with 0x09
    tree.put(0, 1);
    for (int i = 0; i < 3; ++i)
        tree.put(0x7777, 16); // escape values
    tree.put(0, 1);        // the big tree: a single leaf
    tree.put(0, 1);        // skipped bit

    QByteArray palette;
    palette.append(char(0x05));
    palette.append(char(0x0A));
    palette.append(char(0x3F));
    palette.append(char(0x80 | 254)); // keep the other 255 entries
    while (palette.size() < 7)
        palette.append('\0');

    QByteArray frame0;
    frame0.append(char(2)); // palette chunk: (2 * 4) bytes including this one
    frame0 += palette;
    le32(frame0, quint32(4 + pcm.size()));
    frame0 += pcm;
    frame0.append('\0'); // video data (no bits are consumed)
    QByteArray frame1;
    frame1.append('\0');

    QByteArray f;
    f += "SMK2";
    le32(f, 8);
    le32(f, 8);
    le32(f, 2);
    le32(f, 100);            // 100 ms per frame
    le32(f, 0);              // flags: no ring frame
    for (int i = 0; i < 7; ++i)
        le32(f, i == 0 ? quint32(pcm.size()) : 0);
    le32(f, quint32(tree.bytes.size()));
    le32(f, 4);              // mmap, mclr, full, type sizes (unused here)
    le32(f, 4);
    le32(f, 4);
    le32(f, 4);
    for (int i = 0; i < 7; ++i)
        le32(f, i == 0 ? (0x40u << 24 | 11025u) : 0u); // present, raw 8-bit mono
    le32(f, 0);
    le32(f, quint32(frame0.size()));
    le32(f, quint32(frame1.size()));
    f.append(char(1 | 2));   // frame 0: palette + audio track 0
    f.append(char(0));
    f += tree.bytes;
    f += frame0;
    f += frame1;
    return f;
}

} // namespace

class TestSmacker : public QObject
{
    Q_OBJECT

private slots:
    void rejectsGarbage()
    {
        SmackerFile s;
        QString error;
        QVERIFY(!s.open(QByteArray("not a movie at all"), &error));
        QVERIFY(!error.isEmpty());
    }

    void headerAndTiming()
    {
        SmackerFile s;
        QVERIFY(s.open(makeMovie(QByteArray(4, 'x'))));
        QCOMPARE(s.width(), 8);
        QCOMPARE(s.height(), 8);
        QCOMPARE(s.frameCount(), 2);
        QCOMPARE(s.frameMs(), 100.0);
    }

    void decodesFillBlocksAndThePalette()
    {
        SmackerFile s;
        QVERIFY(s.open(makeMovie(QByteArray(4, 'x'))));
        QVERIFY(s.nextFrame());
        QVERIFY(s.paletteChanged());
        QCOMPARE(s.palette()[0], 0xFF1428FFu); // 5, 10 and 63 through the 6-to-8-bit table
        QCOMPARE(s.palette()[1], 0xFF000000u); // kept
        for (int i = 0; i < 64; ++i)
            QCOMPARE(uchar(s.pixels()[i]), uchar(9));
        QVERIFY(s.nextFrame());
        QVERIFY(!s.paletteChanged());
        QVERIFY(!s.nextFrame());
        s.rewind();
        QVERIFY(s.nextFrame());
    }

    void rawAudioIsReturnedAsIs()
    {
        const QByteArray pcm = QByteArray::fromHex("0102030405060708");
        SmackerFile s;
        QVERIFY(s.open(makeMovie(pcm)));
        QVERIFY(s.hasAudio(0));
        QVERIFY(!s.hasAudio(1));
        const SmackerFile::Audio a = s.audio(0);
        QCOMPARE(a.rate, 11025);
        QCOMPARE(a.channels, 1);
        QCOMPARE(a.bits, 8);
        QCOMPARE(a.pcm, pcm);
    }
};

QTEST_GUILESS_MAIN(TestSmacker)
#include "tst_smacker.moc"
