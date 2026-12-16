// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "lessons/KeyMap.h"

#include <QString>
#include <QVector>

namespace qe {

// The mistake analysis of spec 04 §10.3 and the key-statistics block of spec 05 §3.9.

constexpr int kKeyBlockSize = 1266;

// Offsets within the 1266-entry block (typing mode).
namespace keyblock {
constexpr int LetterScore = 0;
constexpr int LetterSpeed = 26;
constexpr int DigitSpeed = 52;
constexpr int PunctSpeed = 62;
constexpr int LowerAccuracy = 84;
constexpr int UpperAccuracy = 110;
constexpr int DigitAccuracy = 162;
constexpr int PunctAccuracy = 172;
constexpr int HandAccuracy = 194;   // + case*2 + hand
constexpr int FingerAccuracy = 198; // + case*9 + finger
constexpr int RowAccuracy = 216;    // + case*5 + (row-1)
constexpr int ShiftMistakes = 226;  // + slot*26 + index
constexpr int MistakeLatency = 434;
constexpr int DroppedMistakes = 538;
constexpr int DoubledMistakes = 642;
constexpr int Transposition = 746;
constexpr int Overlap = 850;
constexpr int WrongRow = 954;
constexpr int WrongColumn = 1058;
constexpr int MirrorImage = 1162;
} // namespace keyblock

struct KeystrokeLog {
    QString expected;            // the lesson text
    QVector<ushort> typed;       // every key typed, Backspace as 8
    QVector<int> intervals;      // ms since the previous keystroke (first counts as 300)
    bool stopOnError = false;
};

// The result block of one lesson (the "last analysis").
QVector<quint16> analyzeKeys(const KeystrokeLog &log, int mode, KeyMap::Kind keyboard);

// merge(A, nA, B, nB)[i] = A[i]==0 ? B[i] : B[i]==0 ? A[i] : (A[i]*nA + B[i]*nB) / (nA + nB)
QVector<quint16> mergeBlocks(const QVector<quint16> &a, int na, const QVector<quint16> &b, int nb);

// Per-mode statistics maintenance after an analysis (spec 05 §7.5): updates the
// session block and the persistent block.
struct KeyStats {
    QVector<quint16> persistent = QVector<quint16>(kKeyBlockSize, 0);
    int persistentCount = 0;
    QVector<quint16> session = QVector<quint16>(kKeyBlockSize, 0);
    int sessionCount = 0;
    QVector<quint16> last = QVector<quint16>(kKeyBlockSize, 0);

    void add(const QVector<quint16> &analysis);
    // What the Key Proficiency report shows.
    QVector<quint16> displayed() const;
};

// Accuracy percent of a key in a block (0 = no data).
int keyAccuracy(const QVector<quint16> &block, QChar c, int mode);

// The user's weakest letters, at most seven (spec 04 §10.3).
QString weakestLetters(const QVector<quint16> &last, const QVector<quint16> &persistent);

// Chapter that introduces a key (spec 04 §3.2), 0 when unknown.
int introChapter(QChar key);

// The chapter to detour to after a proficiency lesson, or 0 (spec 04 §8.4).
int remedialChapter(const QVector<quint16> &lastAnalysis, int knownCount, int currentChapter);

} // namespace qe
