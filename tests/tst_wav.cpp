// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "res/Wav.h"

#include <QTest>

using namespace testutil;

class TestWav : public QObject
{
    Q_OBJECT

    static QByteArray wav(quint16 format, quint16 channels, quint32 rate, const QByteArray &data, bool extraChunk = false)
    {
        QByteArray fmt;
        put16(fmt, format);
        put16(fmt, channels);
        put32(fmt, rate);
        put32(fmt, rate * 2);
        put16(fmt, 2);
        put16(fmt, 16);
        QByteArray body("WAVE", 4);
        if (extraChunk) {
            body.append("LIST", 4);
            put32(body, 3);
            body.append("abc\0", 4); // odd size, padded
        }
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

private slots:
    void parsesFormatAndData()
    {
        qe::WavInfo w;
        QString err;
        const QByteArray file = wav(1, 2, 22050, QByteArray(100, 'x'));
        QVERIFY2(qe::parseWav(file, &w, &err), qPrintable(err));
        QCOMPARE(w.format, quint16(1));
        QCOMPARE(w.channels, quint16(2));
        QCOMPARE(w.sampleRate, 22050u);
        QCOMPARE(w.dataSize, qsizetype(100));
        QCOMPARE(file.mid(w.dataOffset, 100), QByteArray(100, 'x'));
    }

    void skipsOtherChunks()
    {
        qe::WavInfo w;
        const QByteArray file = wav(0x11, 1, 11025, QByteArray(10, 'y'), true);
        QVERIFY(qe::parseWav(file, &w));
        QCOMPARE(w.format, quint16(0x11));
        QCOMPARE(w.dataSize, qsizetype(10));
    }

    void clampsADamagedDataLength()
    {
        qe::WavInfo w;
        QByteArray file = wav(1, 1, 8000, QByteArray(10, 'z'));
        file.chop(4);
        QVERIFY(qe::parseWav(file, &w));
        QCOMPARE(w.dataSize, qsizetype(6));
    }

    void rejectsOtherData()
    {
        qe::WavInfo w;
        QString err;
        QVERIFY(!qe::parseWav(QByteArray("RIFF....AVI LIST"), &w, &err));
        QVERIFY(!qe::parseWav(QByteArray("tiny"), &w, &err));
    }
};

QTEST_GUILESS_MAIN(TestWav)
#include "tst_wav.moc"
