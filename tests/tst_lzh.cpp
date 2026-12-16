// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "res/Crc32.h"
#include "res/Lzh.h"

#include <QRandomGenerator>
#include <QTest>

using namespace testutil;

class TestLzh : public QObject
{
    Q_OBJECT

    static QByteArray text()
    {
        QByteArray t;
        for (int i = 0; i < 300; ++i)
            t += QByteArray("Press the home row keys with your fingers: asdf jkl; ") + QByteArray::number(i % 17) + ' ';
        return t;
    }

    static void roundTrip(const QByteArray &data, size_t block, bool matches, bool skewed)
    {
        const QByteArray payload = lzhPayload(data, block, matches, skewed);
        QString why;
        const QByteArray out = qe::lzhDecompress(payload, quint32(data.size()), &why);
        QVERIFY2(!out.isNull(), qPrintable(why));
        QCOMPARE(out, data);
    }

private slots:
    void crc32MatchesTheStandardCheckValue()
    {
        // The CRC-32 check value of "123456789" is 0xCBF43926 (zlib's crc32()).
        QCOMPARE(qe::crc32("123456789"), 0xCBF43926u);
        QCOMPARE(qe::crc32(QByteArray()), 0u);
    }

    void zeroRunsOfEveryLengthInTheCodeTable()
    {
        // Data whose literal alphabet leaves gaps of every size between used symbols
        // (runs of 3 to 40 unused code lengths).
        for (int gap = 1; gap <= 40; ++gap) {
            QByteArray data;
            for (int i = 0; i < 6; ++i) {
                data.append(char(10 + i * (gap + 1)));
                data.append(char(10 + i * (gap + 1)));
            }
            roundTrip(data, 1000, false, false);
        }
    }

    void emptyData() { roundTrip(QByteArray(), 100, true, false); }
    void singleByte() { roundTrip(QByteArray("x"), 100, true, false); }
    void textWithMatches() { roundTrip(text(), 5000, true, false); }
    void textInManySmallBlocks() { roundTrip(text(), 37, true, false); }
    void textWithoutMatches() { roundTrip(text(), 400, false, false); }
    void runOfOneByteUsesLongMatches() { roundTrip(QByteArray(20000, '\0'), 300, true, false); }
    void constantLiteralBlocks() { roundTrip(QByteArray(900, 'a'), 100, false, false); }

    void randomBytes()
    {
        QRandomGenerator rng(1234);
        QByteArray data;
        for (int i = 0; i < 6000; ++i)
            data.append(char(rng.bounded(256)));
        roundTrip(data, 1000, false, false);
        // Random data with repeated chunks: long distances up to the window size.
        QByteArray repeated = data.left(3000) + data.left(3000) + data.mid(100, 2000);
        roundTrip(repeated, 800, true, false);
    }

    void fewSymbolsWithLongCodes()
    {
        QByteArray data;
        for (int i = 0; i < 400; ++i)
            data.append("abcdefgh"[i * 7 % 8]);
        // Skewed codes use lengths well beyond 7: the unary length extension.
        roundTrip(data, 1000, false, true);
        roundTrip(data, 1000, true, true);
    }

    void detectsACorruptedChecksum()
    {
        const QByteArray data = text();
        QByteArray payload = lzhPayload(data);
        payload[21] = char(payload[21] ^ 0x01); // low byte of the stored CRC-32
        QString why;
        QVERIFY(qe::lzhDecompress(payload, quint32(data.size()), &why).isNull());
        QVERIFY(why.contains(QStringLiteral("CRC")));
    }

    void detectsATruncatedStream()
    {
        const QByteArray data = text();
        const QByteArray payload = lzhPayload(data);
        QString why;
        QVERIFY(qe::lzhDecompress(payload.left(payload.size() / 2), quint32(data.size()), &why).isNull());
        QVERIFY(!why.isEmpty());
    }

    void detectsAWrongExpectedSize()
    {
        const QByteArray data = text();
        const QByteArray payload = lzhPayload(data);
        QVERIFY(qe::lzhDecompress(payload, quint32(data.size() - 1)).isNull());
        QVERIFY(qe::lzhDecompress(payload, quint32(data.size() + 1)).isNull());
    }

    void rejectsGarbage()
    {
        QVERIFY(qe::lzhDecompress(QByteArray("not a GL stream at all, really not"), 10).isNull());
        QByteArray junk = lzhPayload(text());
        for (int i = 22; i < junk.size(); i += 3)
            junk[i] = char(junk[i] ^ 0x5A);
        QVERIFY(qe::lzhDecompress(junk, quint32(text().size())).isNull());
    }
};

QTEST_GUILESS_MAIN(TestLzh)
#include "tst_lzh.moc"
