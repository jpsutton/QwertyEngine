// SPDX-License-Identifier: GPL-3.0-or-later
#include "users/Archive.h"
#include "users/UserStore.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace qe;

class TestUsers : public QObject
{
    Q_OBJECT

    static UserRecord sample()
    {
        UserRecord r;
        r.user.fullName = QStringLiteral("Ada Lovelace");
        r.user.firstName = QStringLiteral("Ada");
        r.user.lastName = QStringLiteral("Lovelace");
        r.user.ageGroup = 1;
        r.user.placementPending = 1;
        r.user.state = 3;
        r.user.mode[0] = {2, 45, 95, 59, 60};
        r.user.mode[1] = {1, 150, 90, 11, 140};
        r.settings.musicFile = QStringLiteral("Jazz.wav");
        r.settings.s[9] = 1;
        r.script.gameDrift = -2;
        r.script.mode[0].chapter = 7;
        r.script.mode[0].sub = 3;
        r.script.mode[1].savedQuizSub = 4;
        r.stats.mode[0].totalTypingMs = 123456;
        r.stats.mode[0].keyAnalysisCount = 3;
        r.stats.mode[0].last = {1, 2000, 100};
        r.stats.mode[0].recent = {{1, 2000, 100}, {2, 3000, 150}};
        r.stats.mode[0].recentSum = {3, 5000, 250};
        r.stats.mode[0].keyProficiency[84] = 91;
        r.stats.mode[0].keyProficiency[1265] = 7;
        HistoryRecord h;
        h.result = {0, 60000, 300};
        h.time = 1000000;
        h.kind = 3;
        h.goalAtTime = 45;
        h.title = QStringLiteral("Quiz 1");
        h.keys = QStringLiteral("asdf");
        r.stats.mode[0].history = {h, h};
        r.ergo.items[3].rating = 0;
        LessonRecord l;
        l.title = QStringLiteral("Home row");
        l.text = QStringLiteral("asdf jkl;\rasdf");
        l.timeLimit = 60;
        l.tag = "Mavis100";
        l.dictationClips = {QStringLiteral("DICT1.WA1")};
        l.definitionFlags[19] = 1;
        r.recent = {l, l};
        return r;
    }

private slots:
    void stringsUseTheArchiveLengthForms()
    {
        ArchiveWriter w;
        w.str(QString(254, QLatin1Char('a')));
        w.str(QString(255, QLatin1Char('b')));
        w.str(QString(70000, QLatin1Char('c')));
        const QByteArray d = w.data();
        QCOMPARE(quint8(d[0]), quint8(254));
        QCOMPARE(quint8(d[1 + 254]), quint8(0xFF)); // 255 characters: 0xFF then u16
        QCOMPARE(quint8(d[1 + 254 + 1]), quint8(255));
        ArchiveReader r(d);
        QCOMPARE(r.str().size(), 254);
        QCOMPARE(r.str().size(), 255);
        QCOMPARE(r.str().size(), 70000);
        QVERIFY(r.ok() && r.atEnd());
    }

    void windows1252RoundTrips()
    {
        const QString s = QStringLiteral("Caf\u00e9 \u201cquoted\u201d \u20ac");
        QCOMPARE(fromWindows1252(toWindows1252(s)), s);
        QCOMPARE(toWindows1252(QStringLiteral("\u20ac")), QByteArray("\x80", 1));
    }

    void counts()
    {
        ArchiveWriter w;
        w.count(5);
        w.count(0xFFFF);
        w.count(70000);
        ArchiveReader r(w.data());
        QCOMPARE(r.count(), 5u);
        QCOMPARE(r.count(), 0xFFFFu);
        QCOMPARE(r.count(), 70000u);
    }

    void aRecordStartsWithTheSignatureAndTheClassHeaders()
    {
        const QByteArray d = writeUserRecord(sample());
        // str "Mavis900" (08 ...), then FF FF 32 00 05 00 "CUser"
        QVERIFY(d.startsWith(QByteArray("\x08Mavis900", 9)));
        QCOMPARE(d.mid(9, 6), QByteArray("\xFF\xFF\x32\x00\x05\x00", 6));
        QCOMPARE(d.mid(15, 5), QByteArray("CUser"));
        // The second CLesson is tagged as a known class: index 11 -> 0x800B.
        QVERIFY(d.contains(QByteArray("\x0B\x80", 2)));
    }

    void aRecordRoundTrips()
    {
        const UserRecord in = sample();
        const QByteArray d = writeUserRecord(in);
        UserRecord out;
        QString err;
        QVERIFY2(readUserRecord(d, &out, &err), qPrintable(err));
        QCOMPARE(out.user.fullName, in.user.fullName);
        QCOMPARE(out.user.ageGroup, quint16(1));
        QCOMPARE(out.user.mode[0].lessonGoal, quint16(45));
        QCOMPARE(out.user.mode[1].knownKeys, quint16(11));
        QCOMPARE(out.settings.musicFile, QStringLiteral("Jazz.wav"));
        QCOMPARE(out.settings.s[9], quint16(1));
        QCOMPARE(out.script.gameDrift, qint16(-2));
        QCOMPARE(out.script.mode[0].chapter, quint16(7));
        QCOMPARE(out.script.mode[1].savedQuizSub, quint16(4));
        QCOMPARE(out.stats.mode[0].totalTypingMs, 123456u);
        QCOMPARE(out.stats.mode[0].recent.size(), 2);
        QCOMPARE(out.stats.mode[0].recentSum.keystrokes, 250u);
        QCOMPARE(out.stats.mode[0].keyProficiency[84], quint16(91));
        QCOMPARE(out.stats.mode[0].keyProficiency[1265], quint16(7));
        QCOMPARE(out.stats.mode[0].history.size(), 2);
        QCOMPARE(out.stats.mode[0].history[1].title, QStringLiteral("Quiz 1"));
        QCOMPARE(out.stats.gameRotation, 0xFFFFFFFFu);
        QCOMPARE(out.ergo.items[3].rating, quint8(0));
        QCOMPARE(out.ergo.items[1].slot[0], quint8(1)); // default "102"
        QCOMPARE(out.recent.size(), 2);
        QCOMPARE(out.recent[1].text, QStringLiteral("asdf jkl;\rasdf"));
        QCOMPARE(out.recent[1].definitionFlags[19], quint16(1));
        QCOMPARE(out.recent[0].dictationClips, QStringList{QStringLiteral("DICT1.WA1")});
        QCOMPARE(writeUserRecord(out), d); // byte-exact
    }

    void rejectsFilesThatAreNotUserRecords()
    {
        UserRecord r;
        QString err;
        QVERIFY(!readUserRecord(QByteArray("hello"), &r, &err));
        QByteArray d = writeUserRecord(sample());
        QVERIFY(!readUserRecord(d.left(d.size() / 2), &r, &err));
    }

    void lessonFilesCarryOneLesson()
    {
        LessonRecord l;
        l.tag = "Mavis100";
        l.title = QStringLiteral("T");
        l.text = QStringLiteral("hello");
        const QByteArray d = writeLessonFile(l);
        QVERIFY(d.startsWith(QByteArray("\xFF\xFF\x32\x00\x07\x00" "CLesson", 13)));
        LessonRecord out;
        QVERIFY(readLessonFile(d, &out));
        QCOMPARE(out.title, QStringLiteral("T"));
        QCOMPARE(out.trailer, quint16(32));
        l.tag = "Mavis900"; // old files end after the string array
        LessonRecord old;
        QVERIFY(readLessonFile(writeLessonFile(l), &old));
        QCOMPARE(old.tag, QByteArray("Mavis900"));
    }

    void theStoreListsLoadsAndDeletes()
    {
        QTemporaryDir dir;
        UserStore store(dir.filePath("users"));
        UserRecord a = sample();
        UserRecord b = sample();
        b.user.fullName = QStringLiteral("bob");
        QVERIFY(store.save(a));
        QVERIFY(store.save(b));
        QFile junk(store.dir() + "/junk.rec");
        QVERIFY(junk.open(QIODevice::WriteOnly));
        junk.write("not a record");
        junk.close();
        const auto list = store.list();
        QCOMPARE(list.size(), 2); // the junk file is not a valid user
        QCOMPARE(list[0].fullName, QStringLiteral("Ada Lovelace"));
        QCOMPARE(list[1].fullName, QStringLiteral("bob"));
        QVERIFY(store.exists(QStringLiteral("bob")));
        UserRecord loaded;
        QVERIFY(store.load(QStringLiteral("bob"), &loaded));
        QCOMPARE(loaded.user.fullName, QStringLiteral("bob"));
        QVERIFY(store.remove(QStringLiteral("bob")));
        QVERIFY(!store.exists(QStringLiteral("bob")));

        const QString out = dir.filePath("export.rec");
        QVERIFY(store.exportFile(QStringLiteral("Ada Lovelace"), out));
        UserStore other(dir.filePath("other"));
        QVERIFY(other.importFile(out));
        QCOMPARE(other.list().size(), 1);
        QVERIFY(!other.importFile(store.dir() + "/junk.rec"));
    }

    void namesAreLettersDigitsSpacesAndHyphens()
    {
        QVERIFY(UserStore::validName(QStringLiteral("Mary-Jane 2")));
        QVERIFY(!UserStore::validName(QStringLiteral("a/b")));
        QVERIFY(!UserStore::validName(QStringLiteral("x.y")));
        QVERIFY(!UserStore::validName(QStringLiteral("   ")));
    }
};

QTEST_GUILESS_MAIN(TestUsers)
#include "tst_users.moc"
