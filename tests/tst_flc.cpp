// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "res/Flc.h"

#include <QTest>

using namespace testutil;

class TestFlc : public QObject
{
    Q_OBJECT

    static QByteArray chunk(quint16 type, const QByteArray &data)
    {
        QByteArray c;
        put32(c, quint32(6 + data.size()));
        put16(c, type);
        c.append(data);
        return c;
    }

    static QByteArray frame(const QList<QByteArray> &chunks)
    {
        QByteArray body;
        for (const QByteArray &c : chunks)
            body.append(c);
        QByteArray f;
        put32(f, quint32(16 + body.size()));
        put16(f, 0xF1FA);
        put16(f, quint16(chunks.size()));
        f.append(QByteArray(8, '\0'));
        f.append(body);
        return f;
    }

    static QByteArray flc(int w, int h, const QList<QByteArray> &frames)
    {
        QByteArray body;
        for (const QByteArray &f : frames)
            body.append(f);
        QByteArray out;
        put32(out, quint32(128 + body.size()));
        put16(out, 0xAF12);
        put16(out, quint16(frames.size()));
        put16(out, quint16(w));
        put16(out, quint16(h));
        put16(out, 8);
        put16(out, 3);
        put32(out, 100); // 100 ms per frame
        out.append(QByteArray(128 - out.size(), '\0'));
        return out + body;
    }

    static QByteArray palette256(int skip, const QList<QRgb> &colors)
    {
        QByteArray d;
        put16(d, 1);
        d.append(char(skip));
        d.append(char(colors.size()));
        for (QRgb c : colors) {
            d.append(char(qRed(c)));
            d.append(char(qGreen(c)));
            d.append(char(qBlue(c)));
        }
        return d;
    }

    static QByteArray brun4x2()
    {
        // Two lines of four pixels: one run of colour index 1.
        QByteArray d;
        for (int y = 0; y < 2; ++y) {
            d.append(char(1)); // packet count
            d.append(char(4)); // repeat 4 times
            d.append(char(1));
        }
        return d;
    }

    static QList<int> row(const QImage &img, int y)
    {
        QList<int> r;
        for (int x = 0; x < img.width(); ++x)
            r.append(img.pixelIndex(x, y));
        return r;
    }

private slots:
    void decodesPaletteByteRunAndDeltas()
    {
        QByteArray delta1; // frame 1: line 0, skip 1, copy one word (9, 9)
        put16(delta1, 1);  // lines
        put16(delta1, 1);  // packets on this line
        delta1.append(char(1));
        delta1.append(char(1));
        delta1.append(char(9));
        delta1.append(char(9));

        QByteArray delta2; // frame 2: skip one line, then fill one word pair (7, 8) twice
        put16(delta2, 1);
        put16(delta2, quint16(0xFFFF)); // skip 1 line
        put16(delta2, 1);
        delta2.append(char(0));
        delta2.append(char(-2));
        delta2.append(char(7));
        delta2.append(char(8));

        const QByteArray data = flc(4, 2,
            {frame({chunk(4, palette256(1, {qRgb(255, 0, 0)})), chunk(15, brun4x2())}),
             frame({chunk(7, delta1)}),
             frame({chunk(7, delta2)})});

        qe::FlcDecoder d;
        QString err;
        QVERIFY2(d.load(data, &err), qPrintable(err));
        QCOMPARE(d.width(), 4);
        QCOMPARE(d.height(), 2);
        QCOMPARE(d.frameCount(), 3);
        QCOMPARE(d.frameDelayMs(), 100);

        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(d.image().format(), QImage::Format_Indexed8);
        QCOMPARE(row(d.image(), 0), (QList<int>{1, 1, 1, 1}));
        QCOMPARE(d.image().color(1), qRgb(255, 0, 0));
        QCOMPARE(d.image().color(0), qRgb(0, 0, 0));

        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(row(d.image(), 0), (QList<int>{1, 9, 9, 1}));
        QCOMPARE(row(d.image(), 1), (QList<int>{1, 1, 1, 1}));

        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(row(d.image(), 0), (QList<int>{1, 9, 9, 1}));
        QCOMPARE(row(d.image(), 1), (QList<int>{7, 8, 7, 8}));
        QVERIFY(d.atEnd());
        QVERIFY(!d.nextFrame(&err));

        d.rewind();
        QVERIFY(!d.atEnd());
        QVERIFY(d.nextFrame(&err));
        QCOMPARE(row(d.image(), 1), (QList<int>{1, 1, 1, 1}));
    }

    void literalByteRunsAndRawCopy()
    {
        QByteArray brun; // 4x1: copy 3 literals, then repeat one byte
        brun.append(char(2));
        brun.append(char(-3));
        brun.append(char(5));
        brun.append(char(6));
        brun.append(char(7));
        brun.append(char(1));
        brun.append(char(8));
        QByteArray raw("\x01\x02\x03\x04", 4);
        qe::FlcDecoder d;
        QString err;
        QVERIFY(d.load(flc(4, 1, {frame({chunk(15, brun)}), frame({chunk(16, raw)})}), &err));
        QVERIFY(d.nextFrame(&err));
        QCOMPARE(row(d.image(), 0), (QList<int>{5, 6, 7, 8}));
        QVERIFY(d.nextFrame(&err));
        QCOMPARE(row(d.image(), 0), (QList<int>{1, 2, 3, 4}));
    }

    void emptyFramesKeepThePreviousImage()
    {
        qe::FlcDecoder d;
        QString err;
        QVERIFY(d.load(flc(4, 2, {frame({chunk(4, palette256(1, {qRgb(1, 2, 3)})), chunk(15, brun4x2())}), frame({})}), &err));
        QVERIFY(d.nextFrame(&err));
        QVERIFY(d.nextFrame(&err));
        QCOMPARE(row(d.image(), 1), (QList<int>{1, 1, 1, 1}));
    }

    void rawCopyToleratesAnUnderstatedChunkSize()
    {
        // The original's encoder writes width*height+4 as the size of a raw-copy chunk
        // although width*height bytes follow the 6-byte header (spec 01 §5).
        QByteArray chunkData("\x01\x02\x03\x04", 4);
        QByteArray wrong;
        put32(wrong, quint32(4 + 4)); // header says 6+4-2
        put16(wrong, 16);
        wrong.append(chunkData);
        QByteArray f = frame({});
        f.append(wrong);
        // fix the frame header: one chunk, frame size covering the raw bytes
        f[6] = 1;
        const quint32 size = quint32(f.size());
        for (int i = 0; i < 4; ++i)
            f[i] = char((size >> (8 * i)) & 0xFF);
        // a second frame after it must be found through the frame size
        QByteArray second = frame({chunk(16, QByteArray("\x09\x09\x09\x09", 4))});
        qe::FlcDecoder d;
        QString err;
        QVERIFY(d.load(flc(4, 1, {f, second}), &err));
        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(row(d.image(), 0), (QList<int>{1, 2, 3, 4}));
        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(row(d.image(), 0), (QList<int>{9, 9, 9, 9}));
    }

    void oneByDeltaOverrunOnOddWidthsIsClipped()
    {
        // Width 3: a packet of two words (4 bytes) from x=0 runs one pixel past the row.
        QByteArray delta;
        put16(delta, 1);
        put16(delta, 1);
        delta.append(char(0));
        delta.append(char(2));
        delta.append(char(5));
        delta.append(char(6));
        delta.append(char(7));
        delta.append(char(8));
        QByteArray fill; // and a fill of two words (4 bytes) from x=1 on the next frame
        put16(fill, 1);
        put16(fill, 1);
        fill.append(char(1));
        fill.append(char(-2));
        fill.append(char(3));
        fill.append(char(4));
        QByteArray raw("\x00\x00\x00", 3);
        qe::FlcDecoder d;
        QString err;
        QVERIFY(d.load(flc(3, 1, {frame({chunk(16, raw)}), frame({chunk(7, delta)}), frame({chunk(7, fill)})}), &err));
        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(row(d.image(), 0), (QList<int>{5, 6, 7}));
        QVERIFY2(d.nextFrame(&err), qPrintable(err));
        QCOMPARE(row(d.image(), 0), (QList<int>{5, 3, 4}));
    }

    void rejectsDamagedFiles()
    {
        qe::FlcDecoder d;
        QString err;
        QVERIFY(!d.load(QByteArray(200, 'x'), &err));
        QByteArray data = flc(4, 2, {frame({chunk(15, brun4x2())})});
        QVERIFY(d.load(data, &err));
        QVERIFY(d.nextFrame(&err));
        QVERIFY(d.load(data.left(data.size() - 5), &err));
        QVERIFY(!d.nextFrame(&err));
        QVERIFY(!err.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestFlc)
#include "tst_flc.moc"
