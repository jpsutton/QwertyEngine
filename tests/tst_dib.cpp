// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "res/Dib.h"

#include <QTest>

using namespace testutil;

class TestDib : public QObject
{
    Q_OBJECT

    static QByteArray header(int w, int h, int bits, int colors)
    {
        QByteArray b;
        put32(b, 40);
        put32(b, quint32(w));
        put32(b, quint32(h));
        put16(b, 1);
        put16(b, quint16(bits));
        put32(b, 0);       // BI_RGB
        put32(b, 0);       // image size
        put32(b, 0);
        put32(b, 0);
        put32(b, quint32(colors));
        put32(b, 0);
        return b;
    }

private slots:
    void decodesAnEightBitBottomUpImageKeepingIndices()
    {
        // 3x2, rows padded to 4 bytes, bottom row stored first. Palette: B,G,R,0.
        QByteArray dib = header(3, 2, 8, 3);
        const char palette[] = {char(0xFF), 0, 0, 0,  0, char(0xFF), 0, 0,  0, 0, char(0xFF), 0};
        dib.append(palette, sizeof palette);
        const char rows[] = {2, 1, 0, 0,   // bottom row (image row 1)
                             0, 1, 2, 0};  // top row (image row 0)
        dib.append(rows, sizeof rows);
        QString err;
        const QImage img = qe::dibToImage(dib, &err);
        QVERIFY2(!img.isNull(), qPrintable(err));
        QCOMPARE(img.format(), QImage::Format_Indexed8);
        QCOMPARE(img.size(), QSize(3, 2));
        QCOMPARE(img.pixelIndex(0, 0), 0);
        QCOMPARE(img.pixelIndex(2, 0), 2);
        QCOMPARE(img.pixelIndex(0, 1), 2);
        QCOMPARE(img.pixelIndex(2, 1), 0);
        QCOMPARE(img.colorTable().size(), 256);
        QCOMPARE(img.color(0), qRgb(0, 0, 255)); // index 0 is blue (B=0xFF)
        QCOMPARE(img.color(2), qRgb(255, 0, 0));
    }

    void palettesOfFewerThanTwoFiftySixEntriesArePadded()
    {
        QByteArray dib = header(1, 1, 8, 2);
        dib.append(QByteArray(8, '\x10'));
        dib.append(QByteArray(4, '\0'));
        const QImage img = qe::dibToImage(dib);
        QVERIFY(!img.isNull());
        QCOMPARE(img.color(255), qRgb(0, 0, 0));
    }

    void decodesOneBitImages()
    {
        QByteArray dib = header(10, 1, 1, 0); // biClrUsed 0 -> 2 entries
        const char palette[] = {0, 0, 0, 0, char(0xFF), char(0xFF), char(0xFF), 0};
        dib.append(palette, sizeof palette);
        const char row[] = {char(0xA5), char(0xC0), 0, 0}; // 1010 0101 11
        dib.append(row, sizeof row);
        const QImage img = qe::dibToImage(dib);
        QVERIFY(!img.isNull());
        const int expected[] = {1, 0, 1, 0, 0, 1, 0, 1, 1, 1};
        for (int x = 0; x < 10; ++x)
            QCOMPARE(img.pixelIndex(x, 0), expected[x]);
    }

    void decodesTwentyFourBit()
    {
        QByteArray dib = header(1, 1, 24, 0);
        const char px[] = {0x10, 0x20, 0x30, 0}; // B, G, R, pad
        dib.append(px, sizeof px);
        const QImage img = qe::dibToImage(dib);
        QVERIFY(!img.isNull());
        QCOMPARE(img.pixel(0, 0), qRgb(0x30, 0x20, 0x10));
    }

    void rejectsDamagedData()
    {
        QString err;
        QVERIFY(qe::dibToImage(QByteArray("short"), &err).isNull());
        QByteArray dib = header(100, 100, 8, 256);
        QVERIFY(qe::dibToImage(dib, &err).isNull()); // pixels missing
        QVERIFY(err.contains(QStringLiteral("cut short")));
    }
};

QTEST_GUILESS_MAIN(TestDib)
#include "tst_dib.moc"
