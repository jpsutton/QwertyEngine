// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

#include <functional>

namespace qe {

// A lesson record of Lesson.res (spec 04 §2).
struct CurriculumRecord {
    quint32 chapter = 0;     // 0-25 typing, 100-106 ten-key, 200 speed test, 210/220 goal tests
    quint32 sub = 0;
    QString title;
    QString mavisIntro;
    QString text;            // literal text, or a content-source keyword when textIsSource
    bool textIsSource = false;
    bool isQuiz = false;
    quint32 quizNumber = 0;
    bool isIntro = false;
    quint32 length = 0;
    QString lessonType;      // LL_INTRO, LL_DRILL, ...
    QString keys;
    bool normalFlag = true;
    quint32 tier = 0;
    QString voiceCode;
    int id = 0;              // the Lesson.res object id
    bool valid = false;

    // Window type: INTRO 0, DRILL 1, PROF 2, LAPTOP 3, CHAMELEON 4, FLY 5, RACE 6,
    // SUB 7, GROC 8, SPACE 9, PENGUIN 12 (spec 04 §2).
    int windowType() const;
};

CurriculumRecord parseCurriculumRecord(const QByteArray &data, int id);

// The lesson records of both curricula, loaded from Lesson.res.
class Curriculum
{
public:
    using Provider = std::function<QByteArray(int id)>;

    // Load every record id of spec 04 §1 through `provider` (Lesson.res objects).
    void load(const Provider &provider);

    // Chapter base ids (spec 04 §2). Mode 0 typing: chapters 0..25; mode 1 ten-key: 0..6.
    static int baseId(int mode, int chapter);
    static int chapterCount(int mode) { return mode ? 7 : 26; }

    // The record at (mode, chapter, sub); `valid` is false when none exists.
    const CurriculumRecord &record(int mode, int chapter, int sub) const;
    const CurriculumRecord &byId(int id) const;
    // Number of lessons of a chapter (records with that chapter and mode).
    int lessonCount(int mode, int chapter) const;

private:
    QHash<int, CurriculumRecord> m_records;
    CurriculumRecord m_none;
};

// Split a 0x07-separated list object into entries (spec 04 §1); a trailing 0x07 or
// NUL is dropped. Text is Windows-1252.
QStringList splitList(const QByteArray &data);

} // namespace qe
