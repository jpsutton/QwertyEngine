// SPDX-License-Identifier: GPL-3.0-or-later
#include "TestUtil.h"
#include "res/IniFile.h"
#include "res/PeResources.h"

#include <QTest>

using namespace testutil;

namespace {

// A minimal PE32 file whose only section (.rsrc) holds the given resources:
// resources[type][id] = data. One language each.
QByteArray buildPe(const std::map<quint32, std::map<quint32, QByteArray>> &resources)
{
    constexpr quint32 kSectionRva = 0x1000;
    constexpr quint32 kRawPointer = 0x200;

    // Directory layout: root, one directory per type, one per (type,id), data entries, data.
    QByteArray dirs;
    QByteArray dataEntries;
    QByteArray data;
    std::vector<std::pair<quint32, std::vector<std::pair<quint32, QByteArray>>>> types;
    for (const auto &[type, ids] : resources) {
        std::vector<std::pair<quint32, QByteArray>> v(ids.begin(), ids.end());
        types.emplace_back(type, v);
    }
    // Sizes of each part so that offsets can be computed in one pass.
    auto dirSize = [](int entries) { return 16 + entries * 8; };
    quint32 rootSize = quint32(dirSize(int(types.size())));
    quint32 typeDirsSize = 0;
    int dataEntryCount = 0;
    for (const auto &t : types) {
        typeDirsSize += quint32(dirSize(int(t.second.size())));
        dataEntryCount += int(t.second.size());
    }
    quint32 idDirsSize = quint32(dataEntryCount * dirSize(1));
    const quint32 dataEntriesStart = rootSize + typeDirsSize + idDirsSize;
    const quint32 dataStart = dataEntriesStart + quint32(dataEntryCount) * 16;

    auto dirHeader = [](QByteArray &b, int ids) {
        put32(b, 0);
        put32(b, 0);
        put32(b, 0);
        put16(b, 0);
        put16(b, quint16(ids));
    };
    QByteArray root, typeDirs, idDirs;
    dirHeader(root, int(types.size()));
    quint32 nextTypeDir = rootSize;
    quint32 nextIdDir = rootSize + typeDirsSize;
    quint32 nextEntry = dataEntriesStart;
    quint32 dataCursor = dataStart;
    for (const auto &t : types) {
        put32(root, t.first);
        put32(root, 0x80000000u | nextTypeDir);
        dirHeader(typeDirs, int(t.second.size()));
        nextTypeDir += quint32(dirSize(int(t.second.size())));
        for (const auto &[id, bytes] : t.second) {
            put32(typeDirs, id);
            put32(typeDirs, 0x80000000u | nextIdDir);
            dirHeader(idDirs, 1);
            put32(idDirs, 0x409); // language
            put32(idDirs, nextEntry);
            nextIdDir += quint32(dirSize(1));
            put32(dataEntries, kSectionRva + dataCursor);
            put32(dataEntries, quint32(bytes.size()));
            put32(dataEntries, 0);
            put32(dataEntries, 0);
            nextEntry += 16;
            data.append(bytes);
            data.append(QByteArray((4 - bytes.size() % 4) % 4, '\0'));
            dataCursor += quint32(bytes.size() + (4 - bytes.size() % 4) % 4);
        }
    }
    const QByteArray section = root + typeDirs + idDirs + dataEntries + data;

    QByteArray pe(0x200, '\0');
    pe[0] = 'M';
    pe[1] = 'Z';
    auto set32 = [&](int at, quint32 v) {
        for (int i = 0; i < 4; ++i)
            pe[at + i] = char((v >> (8 * i)) & 0xFF);
    };
    auto set16 = [&](int at, quint16 v) {
        pe[at] = char(v & 0xFF);
        pe[at + 1] = char(v >> 8);
    };
    set32(0x3C, 0x80);
    pe.replace(0x80, 4, QByteArray("PE\0\0", 4));
    set16(0x80 + 4, 0x14C);  // machine
    set16(0x80 + 6, 1);      // sections
    set16(0x80 + 20, 224);   // optional header size (PE32)
    const int opt = 0x80 + 24;
    set16(opt, 0x10B);
    set32(opt + 96 + 2 * 8, kSectionRva);
    set32(opt + 96 + 2 * 8 + 4, quint32(section.size()));
    const int sec = opt + 224;
    pe.replace(sec, 5, ".rsrc");
    set32(sec + 8, quint32(section.size()));
    set32(sec + 12, kSectionRva);
    set32(sec + 16, quint32(section.size()));
    set32(sec + 20, kRawPointer);
    return pe + section;
}

QByteArray stringBlock(const QStringList &strings)
{
    QByteArray b;
    for (int i = 0; i < 16; ++i) {
        const QString s = i < strings.size() ? strings[i] : QString();
        put16(b, quint16(s.size()));
        for (QChar c : s)
            put16(b, c.unicode());
    }
    return b;
}

} // namespace

class TestPe : public QObject
{
    Q_OBJECT

private slots:
    void readsTheStringTable()
    {
        // Block 1 holds strings 0..15, block 3 holds 32..47.
        const QByteArray exe = buildPe({
            {6, {{1, stringBlock({QStringLiteral("first"), QString(), QStringLiteral("third")})},
                 {3, stringBlock({QStringLiteral("thirty-two"), QStringLiteral("Mavis \u00e9")})}}},
            {5, {{135, QByteArray("dialog-bytes")}}},
        });
        qe::PeResources pe;
        QString err;
        QVERIFY2(pe.parse(exe, &err), qPrintable(err));
        QCOMPARE(pe.string(0), QStringLiteral("first"));
        QCOMPARE(pe.string(2), QStringLiteral("third"));
        QCOMPARE(pe.string(32), QStringLiteral("thirty-two"));
        QCOMPARE(pe.string(33), QStringLiteral("Mavis \u00e9"));
        QCOMPARE(pe.string(1, QStringLiteral("none")), QStringLiteral("none")); // empty strings are absent
        QCOMPARE(pe.resource(qe::PeResources::Dialog, 135), QByteArray("dialog-bytes"));
        QVERIFY(pe.resource(qe::PeResources::Dialog, 136).isNull());
        QCOMPARE(pe.ids(qe::PeResources::String), (QList<quint32>{1, 3}));
    }

    void rejectsOtherFiles()
    {
        qe::PeResources pe;
        QString err;
        QVERIFY(!pe.parse(QByteArray("plain text"), &err));
        QVERIFY(!pe.parse(QByteArray(0x300, 'M'), &err));
    }

    void iniFilesFollowWindowsRules()
    {
        qe::IniFile ini;
        ini.parse(QStringLiteral("; comment\r\n[Paths]\r\nExe = ..\\Win32 \r\n[Mavis Beacon 10]\r\nLessonReqAdult:TYPE=\"010 020\"\r\n[Undocumented]\r\nSwitchMode=0\r\n"));
        QCOMPARE(ini.value(QStringLiteral("paths"), QStringLiteral("EXE")), QStringLiteral("..\\Win32"));
        QCOMPARE(ini.value(QStringLiteral("Mavis Beacon 10"), QStringLiteral("lessonreqadult:type")), QStringLiteral("010 020"));
        QCOMPARE(ini.intValue(QStringLiteral("Undocumented"), QStringLiteral("SwitchMode"), 1), 0);
        QCOMPARE(ini.intValue(QStringLiteral("Undocumented"), QStringLiteral("Missing"), 7), 7);
        QVERIFY(!ini.contains(QStringLiteral("Paths"), QStringLiteral("user")));
    }
};

QTEST_GUILESS_MAIN(TestPe)
#include "tst_pe.moc"
