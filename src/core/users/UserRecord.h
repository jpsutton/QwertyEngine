// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "users/Archive.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

#include <array>

namespace qe {

// The persistent per-user data of spec 05 §3: the record file `<Full Name>.rec`.

// Default adaptive goal per (level, mode): 20/100, 30/150, 45/225 (spec 05 §3.2).
int defaultGoal(int level, int mode);

struct ModeUser {              // CUser fields per mode
    quint16 level = 0;         // 0 Beginner, 1 Intermediate, 2 Advanced
    quint16 lessonGoal = 20;   // adaptive lesson goal G
    quint16 accuracyGoal = 90;
    quint16 knownKeys = 0;     // N
    quint16 userGoal = 20;     // WPM / KPM goal
};

struct UserInfo {              // CUser
    quint16 keyboardStyle = 0; // 0 standard, 1 natural
    QString firstName, lastName, fullName, unused;
    quint16 ageGroup = 2;      // 0 youth, 1 teen, 2 adult
    quint16 placementPending = 0;
    quint16 state = 0;         // 2 created this session, 3 loaded
    std::array<ModeUser, 2> mode;
};

struct SettingsInfo {          // CSettings
    quint16 f1 = 1, f2 = 1, fullScreen = 1;
    quint16 typingMode = 0;    // 0 standard, 1 ten-key
    quint16 f5 = 1;
    quint16 gameFrequency = 1; // 0 never, 1 sometimes, 2 often
    quint16 strictness = 0;
    quint16 display = 0;       // 0 below the example line, 1 overstrike
    quint16 font = 0;          // 0 small, 1 large
    quint16 soundEffects = 2;  // 0 off, 1 on (no digital audio), 2 on (digital)
    quint16 f11 = 0;
    QString musicFile = QStringLiteral("Easy.wav");
    QString lastFolder;
    std::array<quint16, 16> s{}; // option flags S0..S15

    SettingsInfo();
};

struct ModeScript {            // CScript per mode
    quint16 reserved = 0, chapter = 0, sub = 0, failCount = 0, remedialStage = 0, detourActive = 0;
    quint16 returnChapter = 0, proficiencyPending = 0, inExtraPractice = 0, savedQuizSub = 0;
};

struct ScriptInfo {
    qint16 gameDrift = 0;
    std::array<ModeScript, 2> mode;
};

struct Triple {
    quint32 errors = 0, elapsedMs = 0, keystrokes = 0;
};

struct HistoryRecord {
    Triple result;
    quint32 time = 0;
    quint32 kind = 0;          // 1 remedial quiz, 2 speed test, 3 quiz, 4 proficiency, 5 advanced quiz
    quint32 goalAtTime = 0;
    QString title, keys;
};

struct ModeStats {
    quint16 keyAnalysisCount = 0;
    quint32 totalTypingMs = 0;
    Triple last;
    QList<Triple> recent;      // oldest first, at most 5
    Triple recentSum;
    QVector<quint16> keyProficiency = QVector<quint16>(1266, 0);
    QList<HistoryRecord> history; // oldest first, at most 75
};

struct StatsInfo {
    std::array<ModeStats, 2> mode;
    quint32 gameRotation = 0xFFFFFFFFu;
};

struct ErgoItem {
    quint8 rating = 3, extra = 3;
    std::array<quint8, 3> slot{3, 3, 3};
};

struct ErgoInfo {
    std::array<ErgoItem, 14> items;
    ErgoInfo();
};

// A lesson item: custom lesson file body and entry of the recent-lesson list
// (spec 05 §6.2).
struct LessonRecord {
    QByteArray tag = "Mavis900"; // 8 bytes: Mavis900, or Mavis100 (then `trailer` is stored)
    quint16 timeLimit = 0, maxErrors = 0, targetSpeed = 0, accuracyGoal = 0;
    quint16 lessonType = 3;    // 3 classroom, 4 chameleon, 5 flying machine, 6 road race, 7 shark, 8 check-out, 11 speed test, 12 penguin, 13 creature lab
    quint16 mode = 0;
    quint16 sourceId = 0x8000;
    std::array<quint16, 16> optionFlags{}; // L0..L15
    std::array<quint16, 24> definitionFlags{}; // F0..F23
    QString title, description, text, cueMap, unknown15, transcriptionText;
    QStringList dictationClips;
    quint16 trailer = 32;      // only stored with Mavis100
};

struct UserRecord {
    UserInfo user;
    SettingsInfo settings;
    ScriptInfo script;
    StatsInfo stats;
    ErgoInfo ergo;
    QList<LessonRecord> recent; // most recent first, at most 10
};

// Serialize / parse a user record file. readUserRecord fails (false, *error set)
// when the signature is wrong or a field is cut short.
QByteArray writeUserRecord(const UserRecord &r);
bool readUserRecord(const QByteArray &data, UserRecord *out, QString *error = nullptr);

// A custom lesson file: exactly one CLesson object.
QByteArray writeLessonFile(const LessonRecord &lesson);
bool readLessonFile(const QByteArray &data, LessonRecord *out, QString *error = nullptr);

void writeLesson(ArchiveWriter &w, const LessonRecord &l);
LessonRecord readLesson(ArchiveReader &r);

} // namespace qe
