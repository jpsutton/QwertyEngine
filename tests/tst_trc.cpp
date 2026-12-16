// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "res/FileUtil.h"
#include "res/ResourceManager.h"
#include "res/TrcFile.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace testutil;

class TestTrc : public QObject
{
    Q_OBJECT

    static QByteArray blob(int seed, int size)
    {
        QByteArray b;
        for (int i = 0; i < size; ++i)
            b.append(char((i * 31 + seed) % 251));
        return b;
    }

    static void write(const QString &path, const QByteArray &data)
    {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(data);
    }

private slots:
    void readsNamedAndNumberedObjects()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray text = QByteArray("SCREEN MAIN\r\nBACKGROUND 11022\r\n").repeated(40);
        write(dir.filePath("test.res"),
              buildTrc({
                  {1, QStringLiteral("MVCLSRM"), -1, text, 3},
                  {0, QString(), 1151, blob(1, 500), 0},
                  {0, QString(), 12015, blob(2, 3000), 3},
                  {6, QString(), 1151, blob(3, 64), 0}, // same id, other type
                  {6, QStringLiteral("GameHall01"), -1, blob(4, 128), 0},
              }));

        qe::TrcFile f;
        QString err;
        QVERIFY2(f.open(dir.filePath("test.res"), &err), qPrintable(err));
        QCOMPARE(f.entries().size(), 5);

        QCOMPARE(f.read(1, QStringLiteral("mvclsrm"), &err), text);          // case-insensitive
        QCOMPARE(f.read(1, QStringLiteral("MvClsRm"), &err), text);
        QCOMPARE(f.read(0, 1151, &err), blob(1, 500));
        QCOMPARE(f.read(6, 1151, &err), blob(3, 64));                          // type is part of the key
        QCOMPARE(f.read(0, 12015, &err), blob(2, 3000));
        QCOMPARE(f.read(6, QStringLiteral("gamehall01"), &err), blob(4, 128));

        QVERIFY(f.find(0, 9999) == nullptr);
        QVERIFY(f.find(1, QStringLiteral("nothing")) == nullptr);
        QVERIFY(f.find(6, QStringLiteral("MVCLSRM")) == nullptr);              // wrong type
        QVERIFY(f.find(1, QStringLiteral("abcdefghijklmnopqrst")) == nullptr); // 20 characters never match
        QCOMPARE(f.compressionOf(*f.find(1, QStringLiteral("mvclsrm"))), 3);
        QCOMPARE(f.compressionOf(*f.find(0, 1151)), 0);
    }

    void rejectsBadContainers()
    {
        QTemporaryDir dir;
        qe::TrcFile f;
        QString err;
        QVERIFY(!f.open(dir.filePath("missing.res"), &err));
        write(dir.filePath("junk.res"), QByteArray("this is not a container, just text padding").repeated(5));
        QVERIFY(!f.open(dir.filePath("junk.res"), &err));
        QVERIFY(err.contains(QStringLiteral("TRC")));
    }

    void reportsDamagedObjects()
    {
        QTemporaryDir dir;
        QByteArray file = buildTrc({{1, QString(), 7, blob(5, 2000), 3}, {1, QString(), 8, blob(6, 10), 0}});
        // Damage the compressed bitstream of object 7: its record starts at 0x50.
        file[0x50 + 18 + 30] = char(file[0x50 + 18 + 30] ^ 0xFF);
        write(dir.filePath("bad.res"), file);
        qe::TrcFile f;
        QString err;
        QVERIFY2(f.open(dir.filePath("bad.res"), &err), qPrintable(err));
        QVERIFY(f.read(1, 7, &err).isNull());
        QVERIFY(!err.isEmpty());
        QCOMPARE(f.read(1, 8, &err), blob(6, 10)); // the other object is still fine
    }

    void toleratesAFullWidthName()
    {
        // Two objects of the original's Ctrl.res have a 20-byte name with no NUL.
        QTemporaryDir dir;
        QByteArray file = buildTrc({{0, QStringLiteral("IDC_AUDIO_GAMESM_OF"), -1, blob(7, 20), 0}});
        const int nameTable = int(file.size()) - 8 - 24; // name table, then (empty id table), then offsets
        file[nameTable + 19] = char(0xFF);
        write(dir.filePath("full.res"), file);
        qe::TrcFile f;
        QString err;
        QVERIFY2(f.open(dir.filePath("full.res"), &err), qPrintable(err));
        QCOMPARE(f.entries().size(), 1);
        QVERIFY(!f.entries()[0].nameReachable);
        QVERIFY(f.find(0, QStringLiteral("IDC_AUDIO_GAMESM_OF")) == nullptr);
    }

    void resolvesPathsCaseInsensitively()
    {
        QTemporaryDir dir;
        write(dir.filePath("Content/Music/EASY.WAV"), "x");
        write(dir.filePath("Grocery.res"), "y");
        QVERIFY(!qe::resolveCaseInsensitive(dir.path(), QStringLiteral("grocery.res")).isEmpty());
        const QString music = qe::resolveCaseInsensitive(dir.path(), QStringLiteral("content\\music\\easy.wav"));
        QVERIFY(music.endsWith(QStringLiteral("Content/Music/EASY.WAV")));
        QVERIFY(qe::resolveCaseInsensitive(dir.path(), QStringLiteral("nothing.res")).isEmpty());
    }

    void resourceManagerOpensAllInOrderAndSearchesAny()
    {
        QTemporaryDir dir;
        for (const QString &name : qe::ResourceManager::containerNames()) {
            const bool first = name == QLatin1String("mavis.res");
            const bool ctrl = name == QLatin1String("ctrl.res");
            QString shown = name;
            if (name == QLatin1String("sound.res"))
                shown = QStringLiteral("Sound.RES"); // disc case differs
            write(dir.filePath(shown),
                  buildTrc({{0, QString(), 500, first ? blob(1, 8) : ctrl ? blob(2, 8) : blob(3, 8), 0}}));
        }
        qe::ResourceManager rm;
        QString err;
        QVERIFY2(rm.openAll(dir.path(), &err), qPrintable(err));
        QCOMPARE(int(rm.containers().size()), 15);
        QCOMPARE(rm.containers().front()->fileName().toLower(), QStringLiteral("mavis.res"));
        // First container in open order wins for "any" lookups; named lookups are scoped.
        QCOMPARE(rm.readAny(0, 500), blob(1, 8));
        QCOMPARE(rm.read(QStringLiteral("ctrl"), 0, 500), blob(2, 8));
        QCOMPARE(rm.read(QStringLiteral("SOUND.res"), 0, 500), blob(3, 8));
        QVERIFY(rm.has(QStringLiteral("space.res"), 0, 500));
        QVERIFY(!rm.has(QStringLiteral("space.res"), 0, 501));
        QVERIFY(rm.readAny(0, 501).isNull());
    }

    void resourceManagerNamesTheMissingContainer()
    {
        QTemporaryDir dir;
        qe::ResourceManager rm;
        QString err;
        QVERIFY(!rm.openAll(dir.path(), &err));
        QVERIFY(err.contains(QStringLiteral("mavis.res")));
    }
};

QTEST_GUILESS_MAIN(TestTrc)
#include "tst_trc.moc"
