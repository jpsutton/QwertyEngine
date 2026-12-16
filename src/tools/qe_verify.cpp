// SPDX-License-Identifier: GPL-3.0-or-later
// qe-verify: read every object of the original's resource containers and check
// it against the metadata catalog (spec/02-resource-catalog.tsv): that each
// object exists, decompresses with a matching CRC-32, and has the type, size,
// image dimensions, animation size and sound format the catalog lists. Also
// reads the executable's string table when asked.
//
// Output is counts and mismatch descriptions only; it never prints object data.
//
//   qe-verify <run-dir> <catalog.tsv> [--exe <Mavis10.exe>]
#include "audio/PcmClip.h"
#include "res/Dib.h"
#include "res/FileUtil.h"
#include "res/Flc.h"
#include "res/Crc32.h"
#include "res/Smacker.h"
#include "res/PeResources.h"
#include "res/ResourceManager.h"
#include "res/Wav.h"
#include "shell/ScreenScript.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMap>
#include <QTextStream>

namespace {

struct Row {
    QString container;
    int index = 0;
    QString name;
    int id = -1;
    int type = 0;
    int compression = 0;
    quint32 size = 0;
    QString detail;
};

QList<Row> readCatalog(const QString &path, QString *error)
{
    QList<Row> rows;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("cannot read %1: %2").arg(path, f.errorString());
        return rows;
    }
    const QStringList lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
    for (int i = 1; i < lines.size(); ++i) { // line 0 is the header
        QString line = lines[i];
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        if (line.isEmpty())
            continue;
        const QStringList c = line.split(QLatin1Char('\t'));
        if (c.size() < 8) {
            *error = QStringLiteral("catalog line %1 has %2 columns").arg(i + 1).arg(c.size());
            return {};
        }
        Row r;
        r.container = c[0];
        r.index = c[1].toInt();
        r.name = c[2];
        r.id = c[3].isEmpty() ? -1 : c[3].toInt();
        r.type = c[4].toInt();
        r.compression = c[5].toInt();
        r.size = c[6].toUInt();
        r.detail = c[7];
        rows.append(r);
    }
    return rows;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    const QStringList args = app.arguments();
    if (args.size() < 3) {
        out << "usage: qe-verify <run-dir> <catalog.tsv> [--exe <Mavis10.exe>]\n";
        return 2;
    }
    QString exePath;
    const int exeArg = args.indexOf(QStringLiteral("--exe"));
    if (exeArg > 0 && exeArg + 1 < args.size())
        exePath = args[exeArg + 1];

    QString err;
    const QList<Row> catalog = readCatalog(args[2], &err);
    if (catalog.isEmpty()) {
        out << "catalog: " << err << "\n";
        return 2;
    }

    qe::ResourceManager rm;
    if (!rm.openAll(args[1], &err)) {
        out << "FAIL open: " << err << "\n";
        return 1;
    }

    int problems = 0;
    auto problem = [&](const QString &what) {
        ++problems;
        if (problems <= 200)
            out << "MISMATCH " << what << "\n";
    };

    QMap<QString, int> checked;
    int decodedSounds = 0;
    qint64 decodedMs = 0;
    for (const Row &row : catalog) {
        const qe::TrcFile *file = rm.container(row.container);
        const QString label = QStringLiteral("%1 #%2 (%3)")
                                  .arg(row.container)
                                  .arg(row.index)
                                  .arg(row.name.isEmpty() ? QString::number(row.id) : row.name);
        if (!file || row.index >= file->entries().size()) {
            problem(label + QStringLiteral(": object does not exist"));
            continue;
        }
        const qe::ResEntry &e = file->entries()[row.index];
        if (e.name != row.name || e.id != row.id || e.type != row.type)
            problem(label + QStringLiteral(": name, id or type differ from the catalog"));
        if (file->compressionOf(e) != row.compression)
            problem(label + QStringLiteral(": compression method differs"));
        QString why;
        const QByteArray data = file->read(e, &why);
        if (data.isNull()) {
            problem(label + QStringLiteral(": cannot read: ") + why);
            continue;
        }
        if (quint32(data.size()) != row.size)
            problem(label + QStringLiteral(": size %1, catalog says %2").arg(data.size()).arg(row.size));

        if (row.type == 0) {
            QString dibError;
            const QImage img = qe::dibToImage(data, &dibError);
            if (img.isNull()) {
                problem(label + QStringLiteral(": bitmap: ") + dibError);
            } else {
                const int bits = data.size() >= 16 ? uchar(data[14]) : 0;
                const QString got = QStringLiteral("%1x%2x%3").arg(img.width()).arg(img.height()).arg(bits);
                if (got != row.detail)
                    problem(label + QStringLiteral(": bitmap is %1, catalog says %2").arg(got, row.detail));
            }
        } else if (row.type == 1 && row.detail.startsWith(QLatin1String("flc"))) {
            qe::FlcDecoder flc;
            QString flcError;
            if (!flc.load(data, &flcError)) {
                problem(label + QStringLiteral(": animation: ") + flcError);
            } else {
                const QString got = QStringLiteral("flc %1x%2 frames=%3").arg(flc.width()).arg(flc.height()).arg(flc.frameCount());
                if (got != row.detail)
                    problem(label + QStringLiteral(": animation is %1, catalog says %2").arg(got, row.detail));
                while (!flc.atEnd()) {
                    if (!flc.nextFrame(&flcError)) {
                        problem(label + QStringLiteral(": animation frame: ") + flcError);
                        break;
                    }
                }
            }
        } else if (row.type == 6) {
            qe::WavInfo w;
            QString wavError;
            if (!qe::parseWav(data, &w, &wavError)) {
                problem(label + QStringLiteral(": sound: ") + wavError);
            } else {
                const QString got = QStringLiteral("wav fmt=0x%1 ch=%2 rate=%3 datalen=%4")
                                        .arg(w.format, 4, 16, QLatin1Char('0'))
                                        .arg(w.channels)
                                        .arg(w.sampleRate)
                                        .arg(w.dataSize);
                if (got != row.detail)
                    problem(label + QStringLiteral(": sound is %1, catalog says %2").arg(got, row.detail));
                QString decodeError;
                const qe::PcmClipPtr clip = qe::decodeWavClip(data, &decodeError);
                if (!clip) {
                    problem(label + QStringLiteral(": sound does not decode: ") + decodeError);
                } else {
                    ++decodedSounds;
                    if (clip->channels != w.channels || clip->sampleRate != int(w.sampleRate))
                        problem(label + QStringLiteral(": decoded as %1 channel(s) at %2 Hz, header says %3 at %4")
                                    .arg(clip->channels).arg(clip->sampleRate).arg(w.channels).arg(w.sampleRate));
                    if (w.format == 1 && w.blockAlign > 0 && clip->frames != w.dataSize / w.blockAlign)
                        problem(label + QStringLiteral(": PCM sound decodes to %1 frames, data holds %2")
                                    .arg(clip->frames).arg(w.dataSize / w.blockAlign));
                    decodedMs += clip->durationMs();
                }
            }
        }
        ++checked[row.container];
    }

    // Screen scripts: every object of Scripts.res parses, and nothing is left over.
    {
        const qe::TrcFile *scripts = rm.container(QStringLiteral("scripts.res"));
        int parsed = 0;
        for (const qe::ResEntry &e : scripts->entries()) {
            if (e.type != 1)
                continue;
            const QString text = QString::fromLatin1(scripts->read(e));
            const qe::ScreenScript s = qe::parseScreenScript(text);
            ++parsed;
            if (!s.ok)
                problem(QStringLiteral("script %1: %2").arg(e.name, s.error));
            else if (!s.unparsedLines.isEmpty())
                problem(QStringLiteral("script %1: %2 line(s) not consumed, the first starts with \"%3\"")
                            .arg(e.name)
                            .arg(s.unparsedLines.size())
                            .arg(s.unparsedLines.first().split(QLatin1Char(' ')).first()));
        }
        out << "scripts parsed: " << parsed << "\n";
    }

    // Loose files: every Content/*.flc decodes completely; every Content/Music/*.wav
    // has a readable WAVE header. (Smacker movies are only counted.)
    {
        const QString content = qe::resolveCaseInsensitive(args[1], QStringLiteral("Content"));
        int flcCount = 0, musicCount = 0, smkCount = 0;
        qint64 musicMs = 0;
        if (!content.isEmpty()) {
            const QDir dir(content);
            for (const QString &name : dir.entryList(QDir::Files)) {
                const QString lower = name.toLower();
                if (lower.endsWith(QLatin1String(".smk"))) {
                    ++smkCount;
                    // Decode the whole movie and report what came out (numbers only).
                    QFile mf(dir.filePath(name));
                    qe::SmackerFile smk;
                    QString smkError;
                    if (!mf.open(QIODevice::ReadOnly) || !smk.open(mf.readAll(), &smkError)) {
                        problem(QStringLiteral("Content/%1: %2").arg(name, smkError));
                        continue;
                    }
                    int frames = 0, paletteChanges = 0;
                    while (smk.nextFrame()) {
                        ++frames;
                        if (smk.paletteChanged())
                            ++paletteChanges;
                    }
                    out << "  smk " << name << ": " << smk.width() << "x" << smk.height() << ", " << smk.frameCount() << " frames at "
                        << smk.frameMs() << " ms, decoded " << frames << ", palette changes " << paletteChanges << ", last picture crc "
                        << QString::number(qe::crc32(smk.pixels()), 16);
                    for (int t = 0; t < 7; ++t) {
                        if (!smk.hasAudio(t))
                            continue;
                        const qe::SmackerFile::Audio a = smk.audio(t);
                        out << ", audio" << t << " " << a.rate << " Hz " << a.channels << " ch " << a.bits << " bit " << a.pcm.size() << " bytes";
                    }
                    out << "\n";
                    continue;
                }
                if (!lower.endsWith(QLatin1String(".flc")))
                    continue;
                ++flcCount;
                QFile f(dir.filePath(name));
                QString flcError;
                qe::FlcDecoder flc;
                if (!f.open(QIODevice::ReadOnly) || !flc.load(f.readAll(), &flcError)) {
                    problem(QStringLiteral("Content/%1: %2").arg(name, flcError));
                    continue;
                }
                while (!flc.atEnd()) {
                    if (!flc.nextFrame(&flcError)) {
                        problem(QStringLiteral("Content/%1: frame %2: %3").arg(name).arg(flc.currentFrame() + 1).arg(flcError));
                        break;
                    }
                }
            }
            const QString music = qe::resolveCaseInsensitive(content, QStringLiteral("Music"));
            if (!music.isEmpty()) {
                const QDir mdir(music);
                for (const QString &name : mdir.entryList(QDir::Files)) {
                    if (!name.toLower().endsWith(QLatin1String(".wav")))
                        continue;
                    ++musicCount;
                    QFile f(mdir.filePath(name));
                    qe::WavInfo w;
                    QString wavError;
                    const QByteArray bytes = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
                    if (!qe::parseWav(bytes, &w, &wavError)) {
                        problem(QStringLiteral("Content/Music/%1: %2").arg(name, wavError));
                    } else {
                        const qe::PcmClipPtr clip = qe::decodeWavClip(bytes, &wavError);
                        if (!clip)
                            problem(QStringLiteral("Content/Music/%1: does not decode: %2").arg(name, wavError));
                        else
                            musicMs += clip->durationMs();
                    }
                }
            }
        }
        out << "loose files: " << flcCount << " animations decoded, " << musicCount << " music files decoded ("
            << musicMs / 1000 << " s), " << smkCount << " Smacker movies\n";
    }

    // Objects the catalog does not list.
    for (const auto &f : rm.containers()) {
        int listed = 0;
        for (const Row &row : catalog) {
            if (row.container.compare(f->fileName(), Qt::CaseInsensitive) == 0)
                ++listed;
        }
        if (listed != f->entries().size())
            problem(QStringLiteral("%1 holds %2 objects, the catalog lists %3").arg(f->fileName()).arg(f->entries().size()).arg(listed));
    }

    out << "sounds decoded: " << decodedSounds << " (" << decodedMs / 1000 << " s)\n";
    out << "containers opened: " << rm.containers().size() << "\n";
    for (auto it = checked.constBegin(); it != checked.constEnd(); ++it)
        out << "  " << it.key() << ": " << it.value() << " objects checked\n";

    if (!exePath.isEmpty()) {
        qe::PeResources pe;
        if (!pe.load(exePath, &err)) {
            out << "FAIL executable: " << err << "\n";
            ++problems;
        } else {
            out << "executable: " << pe.strings().size() << " strings, "
                << pe.ids(qe::PeResources::Dialog).size() << " dialogs\n";
        }
    }

    if (problems == 0)
        out << "OK: every object matches the catalog\n";
    else
        out << problems << " problem(s)\n";
    return problems == 0 ? 0 : 1;
}
