// SPDX-License-Identifier: GPL-3.0-or-later
#include "lessons/KeyMap.h"
#include "lessons/Random.h"

#include <QTest>

using namespace qe;

class TestKeyMap : public QObject
{
    Q_OBJECT

private slots:
    void standardMapHasTheHomeRow()
    {
        const KeyMap &m = KeyMap::get(KeyMap::Standard);
        const KeyInfo *a = m.find('a');
        QVERIFY(a);
        QCOMPARE(a->row, 3);
        QCOMPARE(a->col, 2);
        QCOMPARE(a->hand, 0);
        QCOMPARE(a->finger, 1);
        QCOMPARE(a->mirror, int(';'));
        QCOMPARE(a->index, 0);
        const KeyInfo *semi = m.find(';');
        QVERIFY(semi);
        QCOMPARE(semi->hand, 1);
        QCOMPARE(semi->finger, 8);
        const KeyInfo *A = m.find('A');
        QCOMPARE(A->shift, 1);
        QCOMPARE(A->mirror, int(':'));
        QVERIFY(m.find(0) == nullptr);
        QCOMPARE(m.find(' ')->row, 5);
        QCOMPARE(m.find('{')->shift, 1);
    }

    void naturalOverridesTheNumberRow()
    {
        const KeyMap &nat = KeyMap::get(KeyMap::Natural);
        QCOMPARE(nat.find('6')->hand, 0);        // the natural keyboard puts 6 on the left hand
        QCOMPARE(KeyMap::get(KeyMap::Standard).find('6')->hand, 1);
        QCOMPARE(nat.find('a')->finger, 1);      // everything else is unchanged
    }

    void keypadHasOnlyTheKeypad()
    {
        const KeyMap &k = KeyMap::get(KeyMap::Keypad);
        QVERIFY(k.find('a') == nullptr);
        QCOMPARE(k.find('5')->row, 2);
        QCOMPARE(k.find('0')->finger, 0);
        QCOMPARE(k.find('.')->index, 10);
        QCOMPARE(k.find('9')->index, 9);
        QCOMPARE(k.rightFrame('5'), 13);
        QCOMPARE(k.leftFrame('5'), 0);
    }

    void guideHandFramesComeFromTheAppendix()
    {
        const KeyMap &m = KeyMap::get(KeyMap::Standard);
        QCOMPARE(m.leftFrame('a'), 3);
        QCOMPARE(m.leftFrame('A'), 3);
        QCOMPARE(m.leftFrame('h'), 0);   // not a left-hand key: the entry is missing (not handled)
        QCOMPARE(m.leftFrame('H'), 1);   // listed as resting pose
        QCOMPARE(m.rightFrame('h'), 5);
        QCOMPARE(m.rightFrame(' '), 3);
        QCOMPARE(m.rightFrame('\r'), 43);
        QCOMPARE(m.leftFrame('\t'), 43);
        QCOMPARE(KeyMap::get(KeyMap::Natural).leftFrame('6'), 43);
        QCOMPARE(KeyMap::get(KeyMap::Natural).rightFrame('6'), 0);
    }

    void everyPrintableAsciiHasAnEntryInTheStandardMap()
    {
        const KeyMap &m = KeyMap::get(KeyMap::Standard);
        for (int c = 32; c < 127; ++c)
            QVERIFY2(m.find(c), qPrintable(QString::number(c)));
    }

    void randomFollowsTheSpecFormula()
    {
        Rand r(42);
        int hist[11] = {};
        for (int i = 0; i < 100000; ++i) {
            const int v = r.range(0, 10);
            QVERIFY(v >= 0 && v <= 10);
            ++hist[v];
        }
        // End points are half as likely as interior values.
        QVERIFY(hist[0] < hist[5] * 0.7);
        QVERIFY(hist[10] < hist[5] * 0.7);
        QCOMPARE(r.range(7, 7), 7);
        QCOMPARE(r.range(9, 3) >= 3 && r.range(9, 3) <= 9, true);
    }
};

QTEST_GUILESS_MAIN(TestKeyMap)
#include "tst_keymap.moc"
