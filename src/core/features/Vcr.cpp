// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/Vcr.h"

#include "session/Session.h"
#include "shell/AviPlayer.h"
#include "shell/Controls.h"
#include "shell/Feature.h"
#include "shell/Shell.h"

#include <QFile>

namespace qe {

namespace {

bool g_disclaimerAccepted = false;

struct Row {
    QString title;
    bool category = false;
    QString file;
    int playlist = -1; // the category a movie row belongs to
};

// VCRAVI.vcf (spec 07 §3.4): `CATEGORY "title" [file]` rows and `"title" <TAB> file` rows.
void parseVcf(const QString &text, QList<Row> *rows, QList<QStringList> *playlists)
{
    QStringList lines = text.split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i];
        line.remove(QLatin1Char('\r'));
        line = line.trimmed();
        if (line.isEmpty())
            continue;
        // The comment rule of the original: a "//" anywhere in the rest of the file discards the line.
        QString rest = lines.mid(i).join(QLatin1Char('\n'));
        if (rest.contains(QLatin1String("//")))
            continue;
        if (line.startsWith(QLatin1String("CATEGORY"), Qt::CaseSensitive) && (line.size() == 8 || line[8] == QLatin1Char(' ') || line[8] == QLatin1Char('\t'))) {
            const int open = line.indexOf(QLatin1Char('"'));
            const int close = open >= 0 ? line.indexOf(QLatin1Char('"'), open + 1) : -1;
            if (open < 0 || close < 0)
                continue;
            Row r;
            r.category = true;
            r.title = line.mid(open + 1, close - open - 1);
            r.file = line.mid(close + 1).trimmed();
            playlists->append(r.file.isEmpty() ? QStringList() : QStringList{r.file});
            r.playlist = int(playlists->size()) - 1;
            rows->append(r);
        } else if (line.startsWith(QLatin1Char('"'))) {
            const int close = line.indexOf(QLatin1Char('"'), 1);
            if (close < 0)
                continue;
            Row r;
            r.title = line.mid(1, close - 1);
            r.file = line.mid(close + 1).trimmed();
            if (!playlists->isEmpty()) {
                r.playlist = int(playlists->size()) - 1;
                (*playlists)[r.playlist].append(r.file);
            }
            rows->append(r);
        }
    }
}

class Vcr : public Feature
{
public:
    explicit Vcr(Shell &s) : Feature(s), m_player(s.stage(), this) {}

    void start() override
    {
        Shell &sh = shell();
        sh.setBackground(11002);
        sh.applyCommonFeatureState();
        sh.setElement(QStringLiteral("IDC_TO_PROGRESS"), ButtonOp::Disable);
        sh.setElement(QStringLiteral("IDC_SETTNGS"), ButtonOp::Disable);
        QFile f(sh.install().dataFile(QStringLiteral("VCRAVI.vcf")));
        if (f.open(QIODevice::ReadOnly))
            parseVcf(QString::fromLatin1(f.readAll()), &m_rows, &m_playlists);
        if (ListBox *l = sh.listBox(12147)) {
            QStringList items;
            for (const Row &r : std::as_const(m_rows))
                items << (r.category ? r.title : QStringLiteral("     ") + r.title);
            l->setItems(items);
            l->setColors(Qt::white, Qt::black);
            if (!m_rows.isEmpty())
                l->setCurrentRow(0, true);
        }
        setButtons(false, false);
        m_player.onFinished = [this](bool ok) { movieEnded(ok); };
        if (sh.prefs().voice && !sh.onceKeySet(QStringLiteral("VcrIntro"))) {
            sh.setOnceKey(QStringLiteral("VcrIntro"));
            sh.playVoice(sh.session()->rng().range(0, 1) ? QStringLiteral("mcvv01") : QStringLiteral("mcvv02"));
        }
        showTitle();
    }

    void shutdown() override
    {
        m_player.stop();
        clearTitle();
        Shell &sh = shell();
        sh.setElement(QStringLiteral("IDC_TO_PROGRESS"), ButtonOp::Enable);
    }

    QString controlClicked(int id) override
    {
        switch (id) {
        case 12012: play(); break;
        case 12013: pausePlay(); break;
        case 12014: stopPlay(); break;
        default: break;
        }
        return QString();
    }

    void listSelectionChanged(int id) override
    {
        if (id == 12147 && !m_playing)
            showTitle();
    }

    void listActivated(int id) override
    {
        if (id == 12147)
            play();
    }

    void applicationActivated(bool active) override
    {
        if (!m_playing)
            return;
        if (!active)
            m_player.pause();
        else if (!m_userPaused)
            m_player.resume();
    }

private:
    void setButtons(bool playing, bool paused)
    {
        Shell &sh = shell();
        sh.setControl(12012, (!playing || paused) ? ButtonOp::Enable : ButtonOp::Disable);
        sh.setControl(12013, playing && !paused ? ButtonOp::Enable : ButtonOp::Disable);
        sh.setControl(12014, playing ? ButtonOp::Enable : ButtonOp::Disable);
    }

    void clearTitle()
    {
        for (const SpritePtr &s : std::as_const(m_title))
            shell().stage().remove(s);
        m_title.clear();
    }

    // The title in glyph bitmaps mavis.res 12032 + (c - 32) from (136,352).
    void drawTitle(const QString &title)
    {
        clearTitle();
        int x = 136;
        for (const QChar c : title) {
            if (c.unicode() < 32 || c.unicode() > 126)
                continue;
            const Bitmap bm = shell().assets().mavis(12032 + (c.unicode() - 32));
            if (bm.isNull())
                continue;
            SpritePtr s = makeBitmapSprite(bm, shell().stage().palette());
            s->pos = QPoint(x, 352);
            s->z = 1;
            s->passThrough = true;
            shell().stage().add(s);
            m_title.append(s);
            x += bm.image.width();
        }
        shell().stage().touch();
    }

    void showTitle()
    {
        ListBox *l = shell().listBox(12147);
        const int row = l ? l->currentRow() : -1;
        drawTitle(row >= 0 && row < m_rows.size() ? m_rows[row].title : QString());
    }

    void play()
    {
        if (m_playing && m_userPaused) {
            m_userPaused = false;
            m_player.resume();
            setButtons(true, false);
            return;
        }
        ListBox *l = shell().listBox(12147);
        const int row = l ? l->currentRow() : -1;
        if (row < 0 || row >= m_rows.size())
            return;
        const Row &r = m_rows[row];
        m_queue = r.category ? m_playlists[r.playlist] : QStringList{r.file};
        m_queueIndex = 0;
        startCurrent();
    }

    void startCurrent()
    {
        Shell &sh = shell();
        if (m_queueIndex >= m_queue.size()) {
            stopPlay();
            return;
        }
        const QString file = m_queue[m_queueIndex];
        // Movie number from the two digits before ".avi" selects the palette carrier (kept for
        // reference; the picture here is true colour).
        sh.fadeVoice(0);
        const QString path = sh.install().aviFile(file);
        if (!AviPlayer::available() || path.isEmpty() || !m_player.play(path, QPoint(148, 52))) {
            sh.showMessage(sh.str(path.isEmpty() ? 10 : 11), {1}, {});
            stopPlay();
            return;
        }
        m_playing = true;
        m_userPaused = false;
        if (ListBox *l = sh.listBox(12147))
            l->setVisible(false);
        setButtons(true, false);
        sh.setElement(QStringLiteral("IDC_GOTO"), ButtonOp::Disable);
        // The title of the movie that is playing.
        for (const Row &r : std::as_const(m_rows))
            if (!r.category && r.file == file) {
                drawTitle(r.title);
                break;
            }
    }

    void pausePlay()
    {
        if (!m_playing)
            return;
        m_userPaused = true;
        m_player.pause();
        setButtons(true, true);
    }

    void stopPlay()
    {
        m_player.stop();
        m_playing = false;
        m_userPaused = false;
        m_queue.clear();
        Shell &sh = shell();
        if (ListBox *l = sh.listBox(12147))
            l->setVisible(true);
        setButtons(false, false);
        sh.setElement(QStringLiteral("IDC_GOTO"), ButtonOp::Enable);
        showTitle();
    }

    void movieEnded(bool ok)
    {
        if (!ok) {
            stopPlay();
            return;
        }
        ++m_queueIndex;
        if (m_queueIndex < m_queue.size())
            startCurrent();
        else
            stopPlay();
    }

    AviPlayer m_player;
    QList<Row> m_rows;
    QList<QStringList> m_playlists;
    QStringList m_queue;
    int m_queueIndex = 0;
    bool m_playing = false, m_userPaused = false;
    QList<SpritePtr> m_title;
};

} // namespace

Feature *createVcr(Shell &shell) { return new Vcr(shell); }

void registerVcrAction(Shell &shell)
{
    shell.registerAction(QStringLiteral("Disclaimer"), [](Shell &s) {
        if (g_disclaimerAccepted) {
            s.navigate(QStringLiteral("mvVCR.fsc"));
            return;
        }
        s.showMessage(s.str(65), {1, 2}, [&s](int id) {
            if (id != 1)
                return;
            g_disclaimerAccepted = true;
            s.navigate(QStringLiteral("mvVCR.fsc"));
        });
    });
    shell.registerFeature(QStringLiteral("VCR"), [](Shell &s) { return createVcr(s); });
}

} // namespace qe
