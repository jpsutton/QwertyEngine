// SPDX-License-Identifier: GPL-3.0-or-later
#include "session/Session.h"

#include "shell/Shell.h"

namespace qe {

Session::Session(GameInstall &install)
    : m_install(install), m_store(install.userDir())
{
    m_curriculum.load([this](int id) { return lessonObject(id); });
    m_course = std::make_unique<Course>(m_curriculum, m_record, m_rng);
}

QByteArray Session::lessonObject(int id)
{
    return m_install.resources().read(QStringLiteral("lesson.res"), quint16(ResType::Data), id);
}

void Session::refreshRequirements()
{
    m_course->setRequirements(LessonRequirements::fromIni(m_install.ini(), m_record.user.ageGroup, mode()));
}

void Session::setRecord(const UserRecord &r)
{
    m_record = r;
    m_loggedIn = true;
    for (int m = 0; m < 2; ++m) {
        KeyStats &k = m_keyStats[size_t(m)];
        k = KeyStats();
        k.persistent = m_record.stats.mode[size_t(m)].keyProficiency;
        if (k.persistent.size() < kKeyBlockSize)
            k.persistent.resize(kKeyBlockSize);
        k.persistentCount = m_record.stats.mode[size_t(m)].keyAnalysisCount;
    }
    refreshRequirements();
}

bool Session::login(const QString &fullName, QString *error)
{
    UserRecord r;
    if (!m_store.load(fullName, &r, error))
        return false;
    r.user.state = 3; // loaded from disk
    setRecord(r);
    m_record.script.gameDrift = 0; // every course initialisation resets it (spec 05 §3.4)
    for (int m = 0; m < 2; ++m)
        m_carryQuizSub[m] = m_record.script.mode[size_t(m)].savedQuizSub;
    // Course initialisation (spec 05 §3.2): placement pending iff chapter and level are 0.
    m_course->initialise();
    return true;
}

void Session::beginNewUser()
{
    UserRecord r;
    r.user.state = 2;
    r.user.ageGroup = 2;
    for (int m = 0; m < 2; ++m) {
        ModeUser &u = r.user.mode[size_t(m)];
        u.level = 0;
        u.lessonGoal = quint16(defaultGoal(0, m));
        u.userGoal = quint16(defaultGoal(0, m));
        u.accuracyGoal = 90;
        u.knownKeys = 0;
    }
    for (int m = 0; m < 2; ++m)
        r.script.mode[size_t(m)].savedQuizSub = m_carryQuizSub[m]; // left over from the previous user
    r.settings.musicFile = m_install.ini().value(QStringLiteral("BackgroundMusic"), QStringLiteral("file"), QStringLiteral("Easy.wav"));
    if (!m_install.digitalAudio()) {
        r.settings.soundEffects = 1;
        r.settings.s[12] = 0;
        r.settings.s[13] = 0;
    }
    setRecord(r);
    m_loggedIn = false; // not signed in until the registration finishes
    m_course->initialise();
}

bool Session::finishNewUser(const QString &fullName, QString *error)
{
    const QString name = fullName.trimmed();
    m_record.user.fullName = name;
    const int space = int(name.indexOf(QLatin1Char(' ')));
    m_record.user.firstName = space < 0 ? name : name.left(space);
    m_record.user.lastName = space < 0 ? QString() : name.mid(space + 1);
    m_loggedIn = true;
    const bool ok = save(error); // written with state 2 ...
    m_record.user.state = 3;     // ... then the sign-in reloads the file: state 3 from here on (spec 05 §5.1)
    return ok;
}

bool Session::save(QString *error)
{
    if (!m_loggedIn || m_record.user.fullName.isEmpty())
        return true;
    for (int m = 0; m < 2; ++m) {
        ModeStats &s = m_record.stats.mode[size_t(m)];
        s.keyProficiency = m_keyStats[size_t(m)].persistent;
        s.keyAnalysisCount = quint16(m_keyStats[size_t(m)].persistentCount);
    }
    for (int m = 0; m < 2; ++m)
        m_carryQuizSub[m] = m_record.script.mode[size_t(m)].savedQuizSub;
    return m_store.save(m_record, error);
}

bool Session::saveAtLogout(QString *error)
{
    if (m_loggedIn && m_course && m_course->current().valid && m_course->current().windowType() < 3)
        m_record.script.mode[size_t(mode())].sub = 0;
    return save(error);
}

void Session::logout()
{
    saveAtLogout();
    m_loggedIn = false;
}

void Session::applyPrefs(AudioPrefs &prefs) const
{
    const SettingsInfo &s = m_record.settings;
    prefs.voice = s.s[13] != 0;
    prefs.music = s.s[12] != 0;
    prefs.effects = s.soundEffects != 0;
}

QString Session::musicFile() const
{
    return m_record.settings.musicFile.isEmpty()
        ? m_install.ini().value(QStringLiteral("BackgroundMusic"), QStringLiteral("file"), QStringLiteral("Easy.wav"))
        : m_record.settings.musicFile;
}

void Session::loadStats()
{
    for (int m = 0; m < 2; ++m) {
        KeyStats &k = m_keyStats[size_t(m)];
        k.persistent = m_record.stats.mode[size_t(m)].keyProficiency;
        k.persistentCount = m_record.stats.mode[size_t(m)].keyAnalysisCount;
    }
}

} // namespace qe
