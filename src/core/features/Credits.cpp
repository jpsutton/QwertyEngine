// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/Credits.h"

#include "res/Dib.h"
#include "session/Session.h"
#include "shell/Feature.h"
#include "shell/Shell.h"

#include <QFile>
#include <QTimer>

namespace qe {

namespace {

class Credits : public Feature
{
public:
    explicit Credits(Shell &s) : Feature(s)
    {
        m_timer.setInterval(20);
        connect(&m_timer, &QTimer::timeout, this, &Credits::tick);
    }

    void start() override
    {
        Shell &sh = shell();
        sh.setBackground(2634);
        m_logo = bitmap(2636, QPoint(89, 117), 10);
        m_roll = roll();
        m_caption = bitmap(2637, QPoint(89, 352), 11);
        if (m_caption)
            m_caption->visible = false;
        if (m_roll)
            m_roll->visible = false;
        m_frame = bitmap(2635, QPoint(0, 0), 5000);
        if (sh.session() && sh.session()->loggedIn())
            sh.session()->save();
        sh.playMusic(QStringLiteral("Credits.wav"), false);
        m_start = sh.now();
        m_timer.start();
    }

    void shutdown() override
    {
        m_timer.stop();
        Stage &st = shell().stage();
        for (const SpritePtr &s : {m_logo, m_caption, m_roll, m_frame, m_closing})
            if (s)
                st.remove(s);
        for (const SpritePtr &s : std::as_const(m_letters))
            st.remove(s);
        // The music flag is cleared so that background music is not restarted while exiting.
        if (shell().session() && shell().session()->loggedIn())
            shell().session()->user().settings.s[12] = 0;
    }

    bool mousePress(const QPoint &, Qt::MouseButton) override { return skip(); }
    bool keyPress(QKeyEvent *) override { return skip(); }

private:
    // The credits pieces use index 0 as the transparent value (round-4 report CR1).
    SpritePtr bitmap(int id, const QPoint &pos, int z)
    {
        const Bitmap bm = shell().assets().mavis(id);
        if (bm.isNull())
            return nullptr;
        SpritePtr s = makeBitmapSprite(bm, shell().stage().palette(), true, 0);
        s->pos = pos;
        s->z = z;
        s->passThrough = true;
        shell().stage().add(s);
        return s;
    }

    // credname.BMP (488x3000) is a disk file: a BMP whose DIB follows the 14-byte file header.
    SpritePtr roll()
    {
        QFile f(shell().install().contentFile(QStringLiteral("credname.BMP")));
        if (!f.open(QIODevice::ReadOnly))
            return nullptr;
        const QByteArray data = f.readAll();
        if (data.size() < 14)
            return nullptr;
        const Bitmap bm = dibToBitmap(QByteArrayView(data.constData() + 14, data.size() - 14));
        if (bm.isNull())
            return nullptr;
        SpritePtr s = makeBitmapSprite(bm, shell().stage().palette(), true, 0);
        s->pos = QPoint(89, 380);
        s->z = 8;
        s->passThrough = true;
        shell().stage().add(s);
        return s;
    }

    bool skip()
    {
        // The first click or key press jumps to the name; the second one exits.
        if (m_skipped) {
            shell().quit();
        } else {
            m_skipped = true;
            m_start = shell().now() - 72300;
        }
        return true;
    }

    void tick()
    {
        Shell &sh = shell();
        const qint64 ms = sh.now() - m_start;
        const int t = int(ms / 100); // tenths of a second
        if (t < 31)
            return;
        if (t < 65) {
            if (m_caption)
                m_caption->visible = true;
        } else if (t > 65 && t < 723) {
            const int y = 380 - (t - 65) * 3380 / 658;
            if (m_roll) {
                m_roll->visible = true;
                m_roll->pos.setY(y);
            }
            if (m_logo)
                m_logo->pos.setY(y - 263);
            if (m_caption) {
                m_caption->visible = true;
                m_caption->pos.setY(y - 28);
            }
        } else if (t > 723) {
            if (!m_namePhase) {
                m_namePhase = true;
                for (const SpritePtr &s : {m_roll, m_logo, m_caption})
                    if (s)
                        s->visible = false;
                const QString name = sh.session() ? sh.session()->user().user.fullName.left(30) : QString();
                if (name.isEmpty()) {
                    sh.quit();
                    return;
                }
                m_name = name;
                m_closing = bitmap(2638, QPoint(89, 139), 12);
                // Glyph bitmaps and the centred start x.
                int total = 0;
                for (const QChar c : m_name) {
                    const Bitmap g = sh.assets().mavis(2533 + (c.unicode() >= 32 && c.unicode() < 127 ? c.unicode() - 32 : 0));
                    m_widths.push_back(g.isNull() ? 8 : g.image.width());
                    m_height = qMax(m_height, g.isNull() ? 17 : g.image.height());
                    total += m_widths.back();
                }
                m_x0 = (640 - total) / 2;
            }
            // Letter k appears in bursts: five letters, 20 ms apart, every half second.
            while (m_shownLetters < m_name.size()) {
                const int k = m_shownLetters;
                const qint64 at = 72800 + 500 * (k / 5) + 20 * (k % 5); // first burst on tick 728 (round-6 CR2)
                if (ms < at)
                    break;
                int x = m_x0;
                for (int i = 0; i < k; ++i)
                    x += m_widths[size_t(i)];
                const QChar c = m_name[k];
                const int y = (480 - m_height) / 2 - 62;
                if (SpritePtr g = bitmap(2533 + (c.unicode() >= 32 && c.unicode() < 127 ? c.unicode() - 32 : 0), QPoint(x, y), 13))
                    m_letters.push_back(g);
                ++m_shownLetters;
            }
            if (t >= 790)
                sh.quit();
        }
        sh.stage().touch();
    }

    QTimer m_timer;
    qint64 m_start = 0;
    bool m_skipped = false, m_namePhase = false;
    SpritePtr m_logo, m_caption, m_roll, m_frame, m_closing;
    QList<SpritePtr> m_letters;
    QString m_name;
    std::vector<int> m_widths;
    int m_height = 0, m_x0 = 0, m_shownLetters = 0;
};

} // namespace

Feature *createCredits(Shell &shell) { return new Credits(shell); }

} // namespace qe
