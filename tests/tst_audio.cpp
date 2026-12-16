// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "audio/AudioEngine.h"
#include "audio/PcmClip.h"

#include <QTest>

#include <cmath>

using namespace testutil;

namespace {

QByteArray riff(const QByteArray &fmt, const QByteArray &data)
{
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

QByteArray pcm16Wav(const QList<qint16> &samples, int channels, int rate)
{
    QByteArray fmt;
    put16(fmt, 1);
    put16(fmt, quint16(channels));
    put32(fmt, quint32(rate));
    put32(fmt, quint32(rate * channels * 2));
    put16(fmt, quint16(channels * 2));
    put16(fmt, 16);
    QByteArray data;
    for (qint16 s : samples)
        put16(data, quint16(s));
    return riff(fmt, data);
}

// A minimal IMA ADPCM encoder (Microsoft block layout) to make test data.
const int kStep[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80,
                       88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
                       598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749,
                       3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635,
                       13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
const int kIndexAdjust[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

QByteArray imaAdpcmWav(const QList<qint16> &mono, int rate, int samplesPerBlock)
{
    const int blockAlign = 4 + (samplesPerBlock - 1) / 2;
    QByteArray fmt;
    put16(fmt, 0x11);
    put16(fmt, 1);
    put32(fmt, quint32(rate));
    put32(fmt, quint32(rate * blockAlign / samplesPerBlock));
    put16(fmt, quint16(blockAlign));
    put16(fmt, 4);
    put16(fmt, 2);
    put16(fmt, quint16(samplesPerBlock));
    QByteArray data;
    for (int start = 0; start + samplesPerBlock <= mono.size(); start += samplesPerBlock) {
        int predictor = mono[start];
        int index = 0;
        put16(data, quint16(qint16(predictor)));
        data.append(char(index));
        data.append(char(0));
        QByteArray nibbles;
        for (int i = 1; i < samplesPerBlock; ++i) {
            int diff = mono[start + i] - predictor;
            int code = 0;
            if (diff < 0) {
                code = 8;
                diff = -diff;
            }
            int step = kStep[index];
            int delta = step >> 3;
            if (diff >= step) {
                code |= 4;
                diff -= step;
                delta += step;
            }
            step >>= 1;
            if (diff >= step) {
                code |= 2;
                diff -= step;
                delta += step;
            }
            step >>= 1;
            if (diff >= step) {
                code |= 1;
                delta += step;
            }
            predictor += (code & 8) ? -delta : delta;
            predictor = qBound(-32768, predictor, 32767);
            index = qBound(0, index + kIndexAdjust[code], 88);
            nibbles.append(char(code));
        }
        for (int i = 0; i + 1 < nibbles.size(); i += 2)
            data.append(char(nibbles[i] | (nibbles[i + 1] << 4)));
        if (nibbles.size() % 2)
            data.append(nibbles.back());
    }
    return riff(fmt, data);
}

QList<qint16> sine(int n, int rate, double hz, double amplitude)
{
    QList<qint16> out;
    for (int i = 0; i < n; ++i)
        out.append(qint16(amplitude * std::sin(2 * M_PI * hz * i / rate)));
    return out;
}

qe::PcmClipPtr silence(int frames, int rate = 22050)
{
    auto c = std::make_shared<qe::PcmClip>();
    c->channels = 1;
    c->sampleRate = rate;
    c->frames = frames;
    c->samples = QByteArray(frames * 2, '\0');
    return c;
}

} // namespace

class TestAudio : public QObject
{
    Q_OBJECT

private slots:
    void decodesPcm16()
    {
        const QList<qint16> samples = sine(2205, 22050, 440, 12000);
        QString err;
        const qe::PcmClipPtr clip = qe::decodeWavClip(pcm16Wav(samples, 1, 22050), &err);
        QVERIFY2(clip, qPrintable(err));
        QCOMPARE(clip->channels, 1);
        QCOMPARE(clip->sampleRate, 22050);
        QCOMPARE(clip->frames, qint64(2205));
        QCOMPARE(clip->durationMs(), qint64(100));
        const auto *s = reinterpret_cast<const qint16 *>(clip->samples.constData());
        for (int i = 0; i < samples.size(); i += 97)
            QCOMPARE(s[i], samples[i]);
    }

    void decodesStereoPcm()
    {
        QList<qint16> lr;
        for (int i = 0; i < 100; ++i) {
            lr.append(qint16(i));
            lr.append(qint16(-i));
        }
        const qe::PcmClipPtr clip = qe::decodeWavClip(pcm16Wav(lr, 2, 11025));
        QVERIFY(clip);
        QCOMPARE(clip->channels, 2);
        QCOMPARE(clip->frames, qint64(100));
    }

    void decodesImaAdpcm()
    {
        const QList<qint16> samples = sine(512 * 4, 22050, 300, 8000);
        QString err;
        const qe::PcmClipPtr clip = qe::decodeWavClip(imaAdpcmWav(samples, 22050, 505), &err);
        QVERIFY2(clip, qPrintable(err));
        QCOMPARE(clip->channels, 1);
        QCOMPARE(clip->sampleRate, 22050);
        QVERIFY(clip->frames >= 505 * 4 - 8);
        // ADPCM is lossy: the decoded wave follows the original closely.
        const auto *s = reinterpret_cast<const qint16 *>(clip->samples.constData());
        double err2 = 0, energy = 0;
        for (int i = 0; i < 505 * 4; ++i) {
            err2 += double(s[i] - samples[i]) * (s[i] - samples[i]);
            energy += double(samples[i]) * samples[i];
        }
        QVERIFY2(err2 < energy * 0.02, "ADPCM output does not follow the input");
    }

    void rejectsDamagedAndUnsupportedSounds()
    {
        QString err;
        QVERIFY(!qe::decodeWavClip(QByteArray("not audio"), &err));
        QByteArray w = pcm16Wav({1, 2, 3}, 1, 8000);
        w[20] = 2; // format tag 2 (MS ADPCM) is not one the engine supports
        QVERIFY(!qe::decodeWavClip(w, &err));
        QVERIFY(err.contains(QStringLiteral("unsupported")));
    }

    void mixerKeepsOneVoiceAndTenEffects()
    {
        qe::AudioEngine audio;
        QVERIFY(audio.open(true));
        const qe::PcmClipPtr longClip = silence(22050 * 30);
        audio.playVoice(longClip);
        QVERIFY(audio.voicePlaying());
        audio.playVoice(longClip); // replaces the first
        QVERIFY(audio.voicePlaying());
        audio.stopVoice(0);
        QVERIFY(!audio.voicePlaying());

        for (int i = 0; i < 14; ++i)
            audio.playEffect(longClip);
        QCOMPARE(audio.effectsPlaying(), 10); // the eleventh and later cut older slots
    }

    void musicContinuesWhenTheSameTrackIsRequested()
    {
        qe::AudioEngine audio;
        QVERIFY(audio.open(true));
        audio.playMusic(QStringLiteral("easy.wav"), silence(22050 * 30), true);
        QVERIFY(audio.musicPlaying());
        QCOMPARE(audio.currentMusic(), QStringLiteral("easy.wav"));
        audio.playMusic(QStringLiteral("EASY.wav"), silence(22050 * 30), true);
        QCOMPARE(audio.currentMusic(), QStringLiteral("EASY.wav")); // a different key replaces it
        audio.playMusic(QStringLiteral("EASY.wav"), silence(10), true);
        QCOMPARE(audio.currentMusic(), QStringLiteral("EASY.wav")); // same key: kept
        audio.stopMusic(0);
        QVERIFY(!audio.musicPlaying());
        QVERIFY(audio.currentMusic().isEmpty());
    }

    void aClosedEngineIsSilentButSafe()
    {
        qe::AudioEngine audio;
        audio.playVoice(silence(100));
        audio.playEffect(silence(100));
        audio.playMusic(QStringLiteral("x"), silence(100), false);
        audio.tick();
        QVERIFY(!audio.voicePlaying());
        QVERIFY(!audio.isOpen());
    }
};

QTEST_GUILESS_MAIN(TestAudio)
#include "tst_audio.moc"
