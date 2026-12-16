// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "lessons/Random.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <functional>

namespace qe {

// The known-key order strings (Lesson.res 9006, spec 04 §4.3).
extern const char *const kTypingKeyOrder;
extern const char *const kTenKeyOrder;

struct DictationCue {
    int position = 0;     // index in the final text where the cue starts
    QString name;         // e.g. DICT1.WA1
};

struct GeneratedText {
    QString text;
    QList<int> checkpoints;   // placement-test checkpoints (positions)
    QList<DictationCue> cues; // dictation cues, in order of appearance
    bool hidden = false;      // transcription / dictation: the source text is not shown
    int exercise = 0;         // transcription exercise 1..12 or dictation letter 1..10
    int dictationLetter = 0;
};

// What the generators need to know about the user and the item being built
// (spec 04 §5, §16).
struct TextRequest {
    int mode = 0;             // 0 typing, 1 ten-key
    int ageGroup = 2;         // 0 youth, 1 teen, 2 adult
    int level = 0;
    int chapter = 0;
    bool spacingTwo = false;
    int knownCount = 0;       // number of known keys (N)
    QString weakLetters;      // the user's weakest letters (spec 04 §10.3)
    bool f19 = false;         // custom item
    bool f23 = false;         // all keys (Game Hall)
    bool normalFlag = true;
    bool columnLayout = false; // F18: ten-key numbers in a column
    QString keys;             // the lesson's key set
    int length = 0;           // target length in characters
    bool textIsSource = true;
    QString source;           // content keyword, or the literal text
};

// Lesson text generators (spec 04 §5). `lists` returns the raw bytes of a
// Lesson.res list or text object by id (empty when it does not exist).
class TextGenerator
{
public:
    using Lists = std::function<QByteArray(int id)>;

    TextGenerator(Lists lists, Rand &rng) : m_lists(std::move(lists)), m_rng(rng) {}

    GeneratedText generate(const TextRequest &req);

    // Content keyword of a stored content-source code (spec 05 §6.2 field #8).
    static QString keywordForCode(int code);

    // The first `knownCount` characters of the order string.
    static QString knownKeys(int mode, int knownCount);
    static QString unknownKeys(int mode, int knownCount);

    // Post-process a raw text (spec 04 §1.1): hard breaks, sentence spacing,
    // placement checkpoints, dictation cues, column layout.
    static GeneratedText postProcess(const QString &raw, bool spacingTwo, bool columnLayout);

    // Exposed for tests.
    QString randomWords(int listId, int target);
    QString entries(int listId, int target);
    QString numeric(const TextRequest &req, int target);
    QString dictionary(const TextRequest &req, int target);
    QString sentences(const TextRequest &req, int target);

private:
    QString pickEntry(const QByteArray &raw);
    QString lengthScaled(int target, int ageGroup) const;

    Lists m_lists;
    Rand &m_rng;
    int m_lastClassic = -1;
};

// A character is "known" when its key is among the first N of the order string;
// capitals count through the shift pseudo-keys `Y` (left shift) and `A` (right shift).
bool isKnownChar(QChar c, const QString &known);

} // namespace qe
