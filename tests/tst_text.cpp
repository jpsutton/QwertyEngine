// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Text.h"

#include <QGuiApplication>
#include <QTest>

using namespace qe;

class TestText : public QObject
{
    Q_OBJECT

    static int inkPixels(const QImage &img)
    {
        int n = 0;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x)
                n += qAlpha(img.pixel(x, y)) > 0 ? 1 : 0;
        return n;
    }

private slots:
    void drawsPlainText()
    {
        const QImage img = renderText(QStringLiteral("Hello world"), QSize(200, 60), Fonts::font(Fonts::Dialog), Qt::black);
        QVERIFY(inkPixels(img) > 20);
    }

    void drawsTextWithCrLfAndPercent()
    {
        const QString text = QStringLiteral("Good job. 95 % Typing 40 WPM 0 errors 38 AWPM\r\n");
        const QImage img = renderText(text, QSize(280, 80), Fonts::font(Fonts::Dialog), Qt::black,
                                      Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap);
        QVERIFY(inkPixels(img) > 50);
    }

    void centresEachLineAndTheBlock()
    {
        // A one-line text in a tall box is centred vertically and horizontally.
        const QImage img = renderText(QStringLiteral("Mid"), QSize(100, 100), Fonts::font(Fonts::Dialog), Qt::black,
                                      Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap);
        int top = -1, bottom = -1, left = 100, right = -1;
        for (int y = 0; y < 100; ++y)
            for (int x = 0; x < 100; ++x)
                if (qAlpha(img.pixel(x, y)) > 0) {
                    if (top < 0)
                        top = y;
                    bottom = y;
                    left = qMin(left, x);
                    right = qMax(right, x);
                }
        QVERIFY(top > 30 && bottom < 70);
        QVERIFY(qAbs((left + right) / 2 - 50) <= 4);
    }
};

QTEST_MAIN(TestText)
#include "tst_text.moc"
