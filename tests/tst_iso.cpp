// SPDX-License-Identifier: GPL-3.0-or-later
// ISO 9660 reading and the disc-image import, on synthetic images built here (no original data).
#include "res/GameImport.h"
#include "res/IsoImage.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QMap>
#include <QTemporaryDir>
#include <QTest>

using namespace qe;

namespace {

struct Node {
    QString name; // as stored with Joliet; the primary tree upper-cases it
    bool dir = false;
    QByteArray data;
    QList<Node> kids;
    // layout
    quint32 block = 0, length = 0;
};

void put32(QByteArray &b, int off, quint32 v)
{
    for (int i = 0; i < 4; ++i) {
        b[off + i] = char(v >> (8 * i));
        b[off + 7 - i] = char(v >> (8 * i));
    }
}

QByteArray record(const QByteArray &name, quint32 block, quint32 length, bool dir, int extraFlags = 0, const QByteArray &susp = {})
{
    int len = 33 + name.size();
    if (name.size() % 2 == 0)
        ++len;
    len += susp.size();
    QByteArray r(len, '\0');
    r[0] = char(len);
    put32(r, 2, block);
    put32(r, 10, length);
    r[25] = char((dir ? 2 : 0) | extraFlags);
    r[32] = char(name.size());
    r.replace(33, name.size(), name);
    r.replace(len - susp.size(), susp.size(), susp);
    return r;
}

// QByteArray::resize leaves new bytes uninitialised, so extend with zeros explicitly.
void grow(QByteArray &b, qsizetype size)
{
    if (b.size() < size)
        b.append(QByteArray(size - b.size(), '\0'));
}

QByteArray ucs2(const QString &s)
{
    QByteArray b;
    for (const QChar c : s) {
        b.append(char(c.unicode() >> 8));
        b.append(char(c.unicode() & 0xFF));
    }
    return b;
}

enum class Names { Joliet, Primary, RockRidge };

// Lay out the directory records of `dir` (one or more 2048-byte blocks); children's blocks must be known.
QByteArray dirBlocks(const Node &dir, quint32 selfBlock, quint32 parentBlock, Names names, quint32 selfLen, quint32 parentLen)
{
    QList<QByteArray> recs;
    recs << record(QByteArray(1, '\0'), selfBlock, selfLen, true) << record(QByteArray(1, '\1'), parentBlock, parentLen, true);
    for (const Node &k : dir.kids) {
        QByteArray name, susp;
        if (names == Names::Joliet) {
            name = ucs2(k.name + (k.dir ? QString() : QStringLiteral(";1")));
        } else {
            QString up = k.name.toUpper();
            if (names == Names::Primary) {
                // 8.3 style, so a long name only survives through Joliet or Rock Ridge
                up = up.left(8);
            } else {
                up = QStringLiteral("N%1").arg(recs.size());
                const QByteArray nm = k.name.toUtf8();
                susp = QByteArray("NM") + char(5 + nm.size()) + char(1) + char(0) + nm;
            }
            name = (up + (k.dir ? QString() : QStringLiteral(";1"))).toLatin1();
        }
        recs << record(name, k.block, k.length, k.dir, 0, susp);
    }
    QByteArray out;
    for (const QByteArray &r : std::as_const(recs)) {
        if ((out.size() % 2048) + r.size() > 2048)
            out.append(QByteArray(2048 - out.size() % 2048, '\0'));
        out.append(r);
    }
    out.append(QByteArray((2048 - out.size() % 2048) % 2048, '\0'));
    return out;
}


// Build an image of `root`'s tree. The directory blocks are written twice when `joliet` (a primary
// and a Joliet tree sharing the file data); with Names::RockRidge the primary tree carries NM entries.
QByteArray buildIso(Node root, bool joliet, Names primaryNames = Names::Primary)
{
    // Block layout: 16 PVD, 17 SVD (optional), 18 terminator, then directories, then files.
    quint32 next = joliet ? 19 : 18;
    QByteArray image(next * 2048, '\0');
    struct Dir {
        Node *node;
        Node *parent;
        quint32 block[2] = {0, 0};
        quint32 len = 0;
    };
    QList<Dir> dirs;
    std::function<void(Node &, Node *)> collect = [&](Node &n, Node *parent) {
        Dir d;
        d.node = &n;
        d.parent = parent;
        dirs.append(d);
        for (Node &k : n.kids)
            if (k.dir)
                collect(k, &n);
    };
    collect(root, nullptr);
    // Directory sizes depend on the names only through their count and length, so compute them from the
    // Joliet encoding (the longest) and reserve that many blocks for both trees.
    for (Dir &d : dirs) {
        d.len = quint32(dirBlocks(*d.node, 0, 0, Names::Joliet, 0, 0).size());
        d.block[0] = next;
        next += d.len / 2048;
        if (joliet) {
            d.block[1] = next;
            next += d.len / 2048;
        }
    }
    std::function<void(Node &)> placeFiles = [&](Node &n) {
        for (Node &k : n.kids) {
            if (k.dir) {
                placeFiles(k);
                continue;
            }
            k.block = next;
            k.length = quint32(k.data.size());
            next += quint32((k.data.size() + 2047) / 2048);
        }
    };
    placeFiles(root);
    auto dirOf = [&](const Node *n) -> Dir & {
        for (Dir &d : dirs)
            if (d.node == n)
                return d;
        return dirs[0];
    };
    for (int tree = 0; tree < (joliet ? 2 : 1); ++tree) {
        for (Dir &d : dirs) {
            for (Node &k : d.node->kids) {
                if (k.dir) {
                    k.block = dirOf(&k).block[tree];
                    k.length = dirOf(&k).len;
                }
            }
        }
        for (Dir &d : dirs) {
            const Dir &p = d.parent ? dirOf(d.parent) : d;
            const QByteArray blocks = dirBlocks(*d.node, d.block[tree], p.block[tree], tree == 1 ? Names::Joliet : (joliet ? Names::Primary : primaryNames), d.len, p.len);
            grow(image, qsizetype(d.block[tree] + d.len / 2048) * 2048);
            image.replace(qsizetype(d.block[tree]) * 2048, blocks.size(), blocks);
        }
    }
    std::function<void(const Node &)> writeFiles = [&](const Node &n) {
        for (const Node &k : n.kids) {
            if (k.dir) {
                writeFiles(k);
                continue;
            }
            grow(image, qsizetype(k.block) * 2048 + (k.data.size() + 2047) / 2048 * 2048);
            image.replace(qsizetype(k.block) * 2048, k.data.size(), k.data);
        }
    };
    writeFiles(root);
    auto descriptor = [&](int type, int tree, bool isJoliet) {
        QByteArray d(2048, '\0');
        d[0] = char(type);
        d.replace(1, 5, "CD001");
        d[6] = 1;
        if (isJoliet) {
            d[88] = '%';
            d[89] = '/';
            d[90] = 'E';
        }
        const QByteArray rr = record(QByteArray(1, '\0'), dirs[0].block[tree], dirs[0].len, true);
        d.replace(156, 34, rr.left(34));
        return d;
    };
    image.replace(16 * 2048, 2048, descriptor(1, 0, false));
    if (joliet)
        image.replace(17 * 2048, 2048, descriptor(2, 1, true));
    QByteArray term(2048, '\0');
    term[0] = char(255);
    term.replace(1, 5, "CD001");
    image.replace((joliet ? 18 : 17) * 2048, 2048, term);
    return image;
}

Node file(const QString &name, const QByteArray &data)
{
    Node n;
    n.name = name;
    n.data = data;
    return n;
}

Node folder(const QString &name, const QList<Node> &kids)
{
    Node n;
    n.name = name;
    n.dir = true;
    n.kids = kids;
    return n;
}

// Raw 2352-byte sectors (mode 1: 12 sync, 4 header, 2048 data, 288 error correction).
QByteArray toRaw(const QByteArray &iso, int dataOffset)
{
    QByteArray out;
    for (qsizetype i = 0; i < iso.size(); i += 2048) {
        QByteArray s(2352, '\0');
        s.replace(dataOffset, 2048, iso.mid(i, 2048));
        out.append(s);
    }
    return out;
}

QByteArray pattern(int size, int seed)
{
    QByteArray b(size, '\0');
    for (int i = 0; i < size; ++i)
        b[i] = char((i * 7 + seed) & 0xFF);
    return b;
}

QByteArray readAll(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

} // namespace

class TestIso : public QObject
{
    Q_OBJECT

    static Node gameTree()
    {
        Node many = folder(QStringLiteral("Practice"), {});
        for (int i = 0; i < 120; ++i)
            many.kids.append(file(QStringLiteral("A long lesson list name %1.lst").arg(i), pattern(10 + i, i)));
        return folder(QString(), {
            folder(QStringLiteral("DirectX"), {file(QStringLiteral("dxsetup.exe"), pattern(5000, 1))}),
            folder(QStringLiteral("Run"), {file(QStringLiteral("mavis.res"), pattern(70000, 2)), file(QStringLiteral("Grocery.res"), pattern(2048, 3)),
                                           folder(QStringLiteral("Content"), {file(QStringLiteral("logo.smk"), pattern(3000, 4))}), many}),
            folder(QStringLiteral("AVIs"), {file(QStringLiteral("BODY01.AVI"), pattern(4100, 5))}),
            file(QStringLiteral("autorun.inf"), "[autorun]\n"),
        });
    }

    static QString writeFile(const QTemporaryDir &dir, const QString &name, const QByteArray &data)
    {
        const QString path = dir.filePath(name);
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            return QString();
        f.write(data);
        return path;
    }

private slots:
    void listsAndCopiesJolietNames()
    {
        QTemporaryDir tmp;
        const QString iso = writeFile(tmp, QStringLiteral("disc.iso"), buildIso(gameTree(), true));
        IsoImage img;
        QString err;
        QVERIFY2(img.open(iso, &err), qPrintable(err));
        QMap<QString, IsoImage::Entry> byPath;
        for (const IsoImage::Entry &e : img.entries())
            byPath.insert(e.path, e);
        QVERIFY(byPath.contains(QStringLiteral("/Run/mavis.res")));
        QVERIFY(byPath.contains(QStringLiteral("/Run/Practice/A long lesson list name 119.lst")));
        QVERIFY(byPath.contains(QStringLiteral("/AVIs/BODY01.AVI")));
        QCOMPARE(byPath.value(QStringLiteral("/Run/mavis.res")).size, quint64(70000));
        QByteArray data;
        QBuffer out(&data);
        QVERIFY(out.open(QIODevice::WriteOnly));
        QVERIFY(img.copyTo(byPath.value(QStringLiteral("/Run/mavis.res")), out, &err));
        QCOMPARE(data, pattern(70000, 2));
    }

    void primaryOnlyAndRockRidgeNames()
    {
        QTemporaryDir tmp;
        IsoImage img;
        // Without Joliet the plain names are the 8.3 ones.
        QString perr;
        QVERIFY2(img.open(writeFile(tmp, QStringLiteral("p.iso"), buildIso(gameTree(), false)), &perr), qPrintable(perr));
        bool run = false;
        for (const IsoImage::Entry &e : img.entries())
            run |= e.path == QStringLiteral("/RUN/MAVIS.RE");
        QVERIFY(run);
        // Rock Ridge restores the real spelling.
        QVERIFY(img.open(writeFile(tmp, QStringLiteral("r.iso"), buildIso(gameTree(), false, Names::RockRidge)), nullptr));
        run = false;
        for (const IsoImage::Entry &e : img.entries())
            run |= e.path == QStringLiteral("/Run/Grocery.res");
        QVERIFY(run);
    }

    void rawSectors()
    {
        QTemporaryDir tmp;
        for (int offset : {16, 24}) {
            IsoImage img;
            QString err;
            QVERIFY2(img.open(writeFile(tmp, QStringLiteral("raw.bin"), toRaw(buildIso(gameTree(), true), offset)), &err), qPrintable(err));
            bool found = false;
            for (const IsoImage::Entry &e : img.entries()) {
                if (e.path == QStringLiteral("/Run/Content/logo.smk")) {
                    found = true;
                    QByteArray data;
                    QBuffer out(&data);
                    QVERIFY(out.open(QIODevice::WriteOnly));
                    QVERIFY(img.copyTo(e, out, &err));
                    QCOMPARE(data, pattern(3000, 4));
                }
            }
            QVERIFY(found);
        }
    }

    void rejectsOtherFiles()
    {
        QTemporaryDir tmp;
        IsoImage img;
        QString err;
        QVERIFY(!img.open(writeFile(tmp, QStringLiteral("x.iso"), QByteArray(100000, 'x')), &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(!img.open(tmp.filePath(QStringLiteral("missing.iso")), &err));
    }

    void importCopiesOnlyTheGame()
    {
        QTemporaryDir tmp;
        const QString iso = writeFile(tmp, QStringLiteral("disc.iso"), buildIso(gameTree(), true));
        const QString dest = tmp.filePath(QStringLiteral("game"));
        quint64 lastTotal = 0;
        const ImportResult r = importDiscImage(iso, dest, [&](quint64 done, quint64 total, const QString &) {
            lastTotal = total;
            return done <= total;
        });
        QVERIFY2(!r.runDir.isEmpty(), qPrintable(r.error));
        QCOMPARE(r.runDir, dest + QStringLiteral("/Run"));
        QCOMPARE(readAll(r.runDir + QStringLiteral("/mavis.res")), pattern(70000, 2));
        QCOMPARE(readAll(r.runDir + QStringLiteral("/Content/logo.smk")), pattern(3000, 4));
        QCOMPARE(readAll(dest + QStringLiteral("/AVIs/BODY01.AVI")), pattern(4100, 5));
        QVERIFY(!QFileInfo::exists(dest + QStringLiteral("/DirectX")));
        QVERIFY(!QFileInfo::exists(dest + QStringLiteral(".partial")));
        QVERIFY(lastTotal > 70000);
        // findRunDir accepts the imported copy and its parent.
        QCOMPARE(findRunDir(dest), r.runDir);
        QCOMPARE(findRunDir(r.runDir), r.runDir);
        // A second import replaces the first.
        QVERIFY(QFile::remove(r.runDir + QStringLiteral("/Grocery.res")));
        QVERIFY(QFile::exists(importDiscImage(iso, dest).runDir + QStringLiteral("/Grocery.res")));
    }

    void importCanBeCancelled()
    {
        QTemporaryDir tmp;
        const QString iso = writeFile(tmp, QStringLiteral("disc.iso"), buildIso(gameTree(), true));
        const QString dest = tmp.filePath(QStringLiteral("game"));
        const ImportResult r = importDiscImage(iso, dest, [](quint64, quint64, const QString &) { return false; });
        QVERIFY(r.runDir.isEmpty());
        QVERIFY(r.error.isEmpty());
        QVERIFY(!QFileInfo::exists(dest));
        QVERIFY(!QFileInfo::exists(dest + QStringLiteral(".partial")));
    }

    void importWithoutGameFilesFails()
    {
        QTemporaryDir tmp;
        const Node other = folder(QString(), {folder(QStringLiteral("Stuff"), {file(QStringLiteral("a.txt"), "hello")})});
        const ImportResult r = importDiscImage(writeFile(tmp, QStringLiteral("o.iso"), buildIso(other, true)), tmp.filePath(QStringLiteral("game")));
        QVERIFY(r.runDir.isEmpty());
        QVERIFY(r.error.contains(QLatin1String("mavis.res")));
    }

    void findRunDirLooksInside()
    {
        QTemporaryDir tmp;
        QVERIFY(QDir().mkpath(tmp.filePath(QStringLiteral("Disc/run"))));
        QVERIFY(!findRunDir(tmp.path()).size());
        writeFile(tmp, QStringLiteral("Disc/run/MAVIS.RES"), "x");
        QCOMPARE(findRunDir(tmp.filePath(QStringLiteral("Disc"))), tmp.filePath(QStringLiteral("Disc/run")));
        QCOMPARE(findRunDir(tmp.path()), tmp.filePath(QStringLiteral("Disc/run")));
        QVERIFY(findRunDir(tmp.filePath(QStringLiteral("none"))).isEmpty());
        QVERIFY(isDiscImagePath(writeFile(tmp, QStringLiteral("a.ISO"), "x")));
        QVERIFY(!isDiscImagePath(tmp.path()));
    }
};

QTEST_APPLESS_MAIN(TestIso)
#include "tst_iso.moc"
