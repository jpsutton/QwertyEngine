// SPDX-License-Identifier: GPL-3.0-or-later
#include "users/CustomLessons.h"
#include "users/UserStore.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace qe;

class TestCustom : public QObject
{
    Q_OBJECT

    static LessonRecord lesson(const QString &title, int mode = 0)
    {
        LessonRecord l;
        l.title = title;
        l.text = QStringLiteral("some text");
        l.mode = quint16(mode);
        l.lessonType = 3;
        return l;
    }

private slots:
    void extensions()
    {
        QCOMPARE(customExtension(0), QStringLiteral("mcq"));
        QCOMPARE(customExtension(1), QStringLiteral("mct"));
    }

    void fileNamesFollowTheClock()
    {
        QTemporaryDir dir;
        const QDateTime t(QDate(2026, 3, 30), QTime(12, 23, 43));
        QCOMPARE(newCustomFileName(dir.path(), t, 0), QStringLiteral("03302343.mcq"));
        QCOMPARE(newCustomFileName(dir.path(), t, 1), QStringLiteral("03302343.mct"));
    }

    void collisionsReplaceTheEighthCharacter()
    {
        QTemporaryDir dir;
        const QDateTime t(QDate(2026, 3, 30), QTime(12, 23, 43));
        QString error;
        QVERIFY(saveCustomLesson(dir.path(), QStringLiteral("03302343.mcq"), lesson(QStringLiteral("one")), &error));
        // A digit as the 8th character jumps straight to 'A'.
        QCOMPARE(newCustomFileName(dir.path(), t, 0), QStringLiteral("0330234A.mcq"));
        QVERIFY(saveCustomLesson(dir.path(), QStringLiteral("0330234A.mcq"), lesson(QStringLiteral("two")), &error));
        QCOMPARE(newCustomFileName(dir.path(), t, 0), QStringLiteral("0330234B.mcq"));
    }

    void listIsSortedByTitleAndFilteredByMode()
    {
        QTemporaryDir dir;
        QVERIFY(saveCustomLesson(dir.path(), QStringLiteral("a.mcq"), lesson(QStringLiteral("zebra"))));
        QVERIFY(saveCustomLesson(dir.path(), QStringLiteral("b.mcq"), lesson(QStringLiteral("Apple"))));
        QVERIFY(saveCustomLesson(dir.path(), QStringLiteral("c.mct"), lesson(QStringLiteral("numbers"), 1)));
        QFile junk(dir.path() + QStringLiteral("/d.mcq"));
        QVERIFY(junk.open(QIODevice::WriteOnly));
        junk.write("not a lesson");
        junk.close();
        const QList<CustomFile> typing = listCustomLessons(dir.path(), 0);
        QCOMPARE(typing.size(), 2);
        QCOMPARE(typing[0].lesson.title, QStringLiteral("Apple"));
        QCOMPARE(typing[1].lesson.title, QStringLiteral("zebra"));
        QCOMPARE(listCustomLessons(dir.path(), 1).size(), 1);
    }

    void deleteAndUndelete()
    {
        QTemporaryDir dir;
        UserStore store(dir.path());
        QVERIFY(saveCustomLesson(store.customDir(), QStringLiteral("x.mcq"), lesson(QStringLiteral("keep me"))));
        QVERIFY(deleteCustomLesson(store, QStringLiteral("x.mcq")));
        QVERIFY(listCustomLessons(store.customDir(), 0).isEmpty());
        QCOMPARE(listCustomLessons(store.toDeleteDir(), 0).size(), 1);
        QVERIFY(undeleteCustomLesson(store, QStringLiteral("x.mcq")));
        QCOMPARE(listCustomLessons(store.customDir(), 0).size(), 1);
        QVERIFY(listCustomLessons(store.toDeleteDir(), 0).isEmpty());
        QVERIFY(!deleteCustomLesson(store, QStringLiteral("missing.mcq")));
    }

    void exportNameUsesAlphanumericsOnly()
    {
        QCOMPARE(defaultExportName(QStringLiteral("My lesson #1, really long"), 0), QStringLiteral("Mylesson.mcq"));
        QCOMPARE(defaultExportName(QStringLiteral("Zahlen 123456789"), 1), QStringLiteral("Zahlen12.mct"));
    }
};

QTEST_GUILESS_MAIN(TestCustom)
#include "tst_custom.moc"
