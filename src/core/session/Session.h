// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "lessons/Course.h"
#include "lessons/Curriculum.h"
#include "lessons/KeyAnalysis.h"
#include "lessons/Random.h"
#include "shell/GameInstall.h"
#include "users/UserStore.h"

#include <optional>

#include <QSet>

#include <memory>

namespace qe {

struct AudioPrefs;
class Shell;

// Everything about the signed-in user and the run (spec 05 §3): the record, the
// course position, the per-mode key statistics, and the user store.
class Session
{
public:
    explicit Session(GameInstall &install);

    UserStore &store() { return m_store; }
    Curriculum &curriculum() { return m_curriculum; }
    Rand &rng() { return m_rng; }
    GameInstall &install() { return m_install; }

    // A lesson chosen from the history, the custom-lesson dialog or the designer, to be
    // played next by the lesson screen or a game; `pendingReplay` marks a replay from
    // the history (F20). `designerGame` keeps the custom game for "play again" in
    // designer mode.
    std::optional<LessonRecord> pendingLesson;
    bool pendingReplay = false;
    std::optional<LessonRecord> designerGame;

    bool loggedIn() const { return m_loggedIn; }
    UserRecord &user() { return m_record; }
    const UserRecord &user() const { return m_record; }
    Course &course() { return *m_course; }
    int mode() const { return m_record.settings.typingMode ? 1 : 0; }
    KeyStats &keyStats(int mode) { return m_keyStats[size_t(mode)]; }

    // Sign in an existing user by full name; marks the record "loaded".
    bool login(const QString &fullName, QString *error = nullptr);
    // A new user with defaults (spec 05 §3.2). Not saved until save().
    void beginNewUser();
    // Make the new user permanent: set the name, save, sign in.
    bool finishNewUser(const QString &fullName, QString *error = nullptr);
    // Save the record (statistics blocks are copied back first). No-op when nobody is signed in.
    bool save(QString *error = nullptr);
    // The save made at logout (switching user, exit): the course position falls back to the chapter
    // start when the next item is an INTRO, DRILL or PROF lesson (spec 04 §8.2).
    bool saveAtLogout(QString *error = nullptr);
    void logout();

    // Settings -> the shell's sound switches and the music file (spec 07 §2.3).
    void applyPrefs(AudioPrefs &prefs) const;
    QString musicFile() const;

    // Lesson.res lists and texts by id.
    QByteArray lessonObject(int id);
    // Requirements from the INI for the user's age group and mode.
    void refreshRequirements();

    // The current mode's known keys, lesson text options, etc. derive from the record.
    bool spacingTwo() const { return m_record.settings.s[7] == 0; }

    // Reset the in-memory statistics for the current user and mode from the record.
    void loadStats();

private:
    void setRecord(const UserRecord &r);

    GameInstall &m_install;
    UserStore m_store;
    Curriculum m_curriculum;
    Rand m_rng;
    UserRecord m_record;
    std::unique_ptr<Course> m_course;
    std::array<KeyStats, 2> m_keyStats;
    bool m_loggedIn = false;
    // The program-wide savedQuizSub pair (spec 05 §3.2): a new user inherits the previous user's value.
    quint16 m_carryQuizSub[2] = {0, 0};
};

} // namespace qe
