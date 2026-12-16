// SPDX-License-Identifier: GPL-3.0-or-later
#include "users/UserRecord.h"

namespace qe {

int defaultGoal(int level, int mode)
{
    static const int table[3][2] = {{20, 100}, {30, 150}, {45, 225}};
    return table[qBound(0, level, 2)][mode ? 1 : 0];
}

SettingsInfo::SettingsInfo()
{
    // Defaults of spec 05 §3.3, assuming digital audio is available.
    s.fill(0);
    s[3] = 1;
    s[4] = 1;
    s[5] = 1;
    s[7] = 1;
    s[8] = 1;
    s[10] = 1;
    s[12] = 1;
    s[13] = 1;
}

ErgoInfo::ErgoInfo()
{
    static const char *ratingSets[14] = {"333", "102", "012", "201", "021", "120", "201", "120", "012", "210", "102", "012", "120", "333"};
    for (int i = 0; i < 14; ++i) {
        for (int k = 0; k < 3; ++k)
            items[size_t(i)].slot[size_t(k)] = quint8(ratingSets[i][k] - '0');
    }
}

namespace {

constexpr const char *kSignature = "Mavis900";

void writeUser(ArchiveWriter &w, const UserInfo &u)
{
    w.u16(u.keyboardStyle);
    w.str(u.firstName);
    w.str(u.lastName);
    w.str(u.fullName);
    w.str(u.unused);
    w.u16(u.ageGroup);
    w.u16(u.placementPending);
    w.u16(u.state);
    for (const ModeUser &m : u.mode) {
        w.u16(m.level);
        w.u16(m.lessonGoal);
        w.u16(m.accuracyGoal);
        w.u16(m.knownKeys);
        w.u16(m.userGoal);
    }
}

void readUser(ArchiveReader &r, UserInfo &u)
{
    u.keyboardStyle = r.u16();
    u.firstName = r.str();
    u.lastName = r.str();
    u.fullName = r.str();
    u.unused = r.str();
    u.ageGroup = r.u16();
    u.placementPending = r.u16();
    u.state = r.u16();
    for (ModeUser &m : u.mode) {
        m.level = r.u16();
        m.lessonGoal = r.u16();
        m.accuracyGoal = r.u16();
        m.knownKeys = r.u16();
        m.userGoal = r.u16();
    }
}

void writeSettings(ArchiveWriter &w, const SettingsInfo &s)
{
    for (quint16 v : {s.f1, s.f2, s.fullScreen, s.typingMode, s.f5, s.gameFrequency, s.strictness, s.display, s.font,
                      s.soundEffects, s.f11})
        w.u16(v);
    w.str(s.musicFile);
    w.str(s.lastFolder);
    for (quint16 v : s.s)
        w.u16(v);
}

void readSettings(ArchiveReader &r, SettingsInfo &s)
{
    s.f1 = r.u16();
    s.f2 = r.u16();
    s.fullScreen = r.u16();
    s.typingMode = r.u16();
    s.f5 = r.u16();
    s.gameFrequency = r.u16();
    s.strictness = r.u16();
    s.display = r.u16();
    s.font = r.u16();
    s.soundEffects = r.u16();
    s.f11 = r.u16();
    s.musicFile = r.str();
    s.lastFolder = r.str();
    for (quint16 &v : s.s)
        v = r.u16();
}

void writeScript(ArchiveWriter &w, const ScriptInfo &s)
{
    w.u16(quint16(s.gameDrift));
    for (const ModeScript &m : s.mode) {
        for (quint16 v : {m.reserved, m.chapter, m.sub, m.failCount, m.remedialStage, m.detourActive, m.returnChapter,
                          m.proficiencyPending, m.inExtraPractice, m.savedQuizSub})
            w.u16(v);
    }
}

void readScript(ArchiveReader &r, ScriptInfo &s)
{
    s.gameDrift = qint16(r.u16());
    for (ModeScript &m : s.mode) {
        m.reserved = r.u16();
        m.chapter = r.u16();
        m.sub = r.u16();
        m.failCount = r.u16();
        m.remedialStage = r.u16();
        m.detourActive = r.u16();
        m.returnChapter = r.u16();
        m.proficiencyPending = r.u16();
        m.inExtraPractice = r.u16();
        m.savedQuizSub = r.u16();
    }
}

void writeTriple(ArchiveWriter &w, const Triple &t)
{
    w.u32(t.errors);
    w.u32(t.elapsedMs);
    w.u32(t.keystrokes);
}

Triple readTriple(ArchiveReader &r)
{
    Triple t;
    t.errors = r.u32();
    t.elapsedMs = r.u32();
    t.keystrokes = r.u32();
    return t;
}

void writeStats(ArchiveWriter &w, const StatsInfo &s)
{
    for (const ModeStats &m : s.mode) {
        w.u16(m.keyAnalysisCount);
        w.u32(m.totalTypingMs);
        w.u16(quint16(m.history.size()));
        w.u16(quint16(m.recent.size()));
        writeTriple(w, m.last);
        for (const Triple &t : m.recent)
            writeTriple(w, t);
        writeTriple(w, m.recentSum);
        for (int i = 0; i < 1266; ++i)
            w.u16(i < m.keyProficiency.size() ? m.keyProficiency[i] : 0);
        for (const HistoryRecord &h : m.history) {
            writeTriple(w, h.result);
            w.u32(h.time);
            w.u32(h.kind);
            w.u32(0);
            w.u32(0);
            w.u32(h.goalAtTime);
            w.str(h.title);
            w.str(h.keys);
        }
    }
    w.u32(s.gameRotation);
}

void readStats(ArchiveReader &r, StatsInfo &s)
{
    for (ModeStats &m : s.mode) {
        m.keyAnalysisCount = r.u16();
        m.totalTypingMs = r.u32();
        const quint16 historyCount = r.u16();
        const quint16 recentCount = r.u16();
        m.last = readTriple(r);
        m.recent.clear();
        for (quint16 i = 0; i < recentCount && r.ok(); ++i)
            m.recent.append(readTriple(r));
        m.recentSum = readTriple(r);
        for (int i = 0; i < 1266; ++i)
            m.keyProficiency[i] = r.u16();
        m.history.clear();
        for (quint16 i = 0; i < historyCount && r.ok(); ++i) {
            HistoryRecord h;
            h.result = readTriple(r);
            h.time = r.u32();
            h.kind = r.u32();
            r.u32();
            r.u32();
            h.goalAtTime = r.u32();
            h.title = r.str();
            h.keys = r.str();
            m.history.append(h);
        }
    }
    s.gameRotation = r.u32();
}

} // namespace

void writeLesson(ArchiveWriter &w, const LessonRecord &l)
{
    QByteArray tag = l.tag.left(8);
    tag.append(QByteArray(8 - tag.size(), ' '));
    w.raw(tag);
    w.u16(l.timeLimit);
    w.u16(l.maxErrors);
    w.u16(l.targetSpeed);
    w.u16(l.accuracyGoal);
    w.u16(l.lessonType);
    w.u16(l.mode);
    w.u16(l.sourceId);
    for (quint16 v : l.optionFlags)
        w.u16(v);
    for (quint16 v : l.definitionFlags)
        w.u16(v);
    w.str(l.title);
    w.str(l.description);
    w.str(l.text);
    w.str(l.cueMap);
    w.str(l.unknown15);
    w.str(l.transcriptionText);
    w.stringArray(l.dictationClips);
    if (l.tag == "Mavis100")
        w.u16(l.trailer);
}

LessonRecord readLesson(ArchiveReader &r)
{
    LessonRecord l;
    l.tag = r.raw(8);
    l.timeLimit = r.u16();
    l.maxErrors = r.u16();
    l.targetSpeed = r.u16();
    l.accuracyGoal = r.u16();
    l.lessonType = r.u16();
    l.mode = r.u16();
    l.sourceId = r.u16();
    for (quint16 &v : l.optionFlags)
        v = r.u16();
    for (quint16 &v : l.definitionFlags)
        v = r.u16();
    l.title = r.str();
    l.description = r.str();
    l.text = r.str();
    l.cueMap = r.str();
    l.unknown15 = r.str();
    l.transcriptionText = r.str();
    l.dictationClips = r.stringArray();
    if (l.tag == "Mavis100")
        l.trailer = r.u16();
    return l;
}

QByteArray writeUserRecord(const UserRecord &rec)
{
    ArchiveWriter w;
    w.str(QString::fromLatin1(kSignature));
    w.objectHeader(QStringLiteral("CUser"), 50);
    writeUser(w, rec.user);
    w.objectHeader(QStringLiteral("CSettings"), 90);
    writeSettings(w, rec.settings);
    w.objectHeader(QStringLiteral("CScript"), 50);
    writeScript(w, rec.script);
    w.objectHeader(QStringLiteral("CStats"), 60);
    writeStats(w, rec.stats);
    w.objectHeader(QStringLiteral("CErgonomicsSettings"), 50);
    for (const ErgoItem &e : rec.ergo.items) {
        w.u8(e.extra); // byte 0 `extra`, byte 1 `rating` (spec 05 §3.6)
        w.u8(e.rating);
        for (quint8 s : e.slot)
            w.u8(s);
    }
    const int recent = qMin(10, int(rec.recent.size()));
    w.u16(quint16(recent));
    for (int i = 0; i < recent; ++i) {
        w.objectHeader(QStringLiteral("CLesson"), 50);
        writeLesson(w, rec.recent[i]);
    }
    return w.data();
}

bool readUserRecord(const QByteArray &data, UserRecord *out, QString *error)
{
    auto fail = [&](const QString &why) {
        if (error)
            *error = why;
        return false;
    };
    ArchiveReader r(data);
    if (r.str() != QLatin1String(kSignature) || !r.ok())
        return fail(QStringLiteral("not a Mavis user file"));
    UserRecord rec;
    if (r.objectClass() != QLatin1String("CUser"))
        return fail(QStringLiteral("no user object"));
    readUser(r, rec.user);
    if (!r.ok())
        return fail(QStringLiteral("the user object is cut short"));
    if (r.objectClass() == QLatin1String("CSettings"))
        readSettings(r, rec.settings);
    if (r.objectClass() == QLatin1String("CScript"))
        readScript(r, rec.script);
    if (r.objectClass() == QLatin1String("CStats"))
        readStats(r, rec.stats);
    if (r.objectClass() == QLatin1String("CErgonomicsSettings")) {
        for (ErgoItem &e : rec.ergo.items) {
            e.extra = r.u8();
            e.rating = r.u8();
            for (quint8 &s : e.slot)
                s = r.u8();
        }
    }
    const quint16 recent = r.u16();
    for (quint16 i = 0; i < recent && r.ok(); ++i) {
        if (r.objectClass() != QLatin1String("CLesson"))
            break;
        rec.recent.append(readLesson(r));
    }
    if (!r.ok())
        return fail(QStringLiteral("the user record is cut short"));
    *out = rec;
    return true;
}

QByteArray writeLessonFile(const LessonRecord &lesson)
{
    ArchiveWriter w;
    w.objectHeader(QStringLiteral("CLesson"), 50);
    writeLesson(w, lesson);
    return w.data();
}

bool readLessonFile(const QByteArray &data, LessonRecord *out, QString *error)
{
    ArchiveReader r(data);
    if (r.objectClass() != QLatin1String("CLesson")) {
        if (error)
            *error = QStringLiteral("not a custom lesson file");
        return false;
    }
    LessonRecord l = readLesson(r);
    if (!r.ok()) {
        if (error)
            *error = QStringLiteral("the lesson file is cut short");
        return false;
    }
    *out = l;
    return true;
}

} // namespace qe
