// SPDX-License-Identifier: GPL-3.0-or-later
#include "gfx/Stage.h"

#include <QTest>

using namespace qe;

namespace {

QImage indexedImage(int w, int h, const QList<QRgb> &table, uchar fill)
{
    QImage img(w, h, QImage::Format_Indexed8);
    img.setColorTable(table);
    img.fill(fill);
    return img;
}

} // namespace

class TestStage : public QObject
{
    Q_OBJECT

private slots:
    void nearestTranslationKeepsExactMatchesAtTheirIndex()
    {
        Palette screen = blackPalette();
        screen[3] = qRgb(10, 20, 30);
        screen[7] = qRgb(10, 20, 30); // a duplicate colour
        Palette src = blackPalette();
        src[7] = qRgb(10, 20, 30);
        const Translation t = nearestTranslation(src, screen);
        QCOMPARE(int(t[7]), 7); // same index with the same colour stays
    }

    void nearestTranslationPicksTheFirstClosestEntry()
    {
        Palette screen = blackPalette();
        screen[10] = qRgb(200, 0, 0);
        screen[20] = qRgb(200, 0, 0);
        Palette src = blackPalette();
        src[5] = qRgb(199, 0, 0);
        const Translation t = nearestTranslation(src, screen);
        QCOMPARE(int(t[5]), 10); // distance 1 (< 2) stops at the first match
        QCOMPARE(int(t[0]), 0);  // black maps to the identical black at index 0
    }

    void identityIsRecognised()
    {
        Palette p = blackPalette();
        for (int i = 0; i < 256; ++i)
            p[size_t(i)] = qRgb(i, 255 - i, i / 2);
        QVERIFY(isIdentity(nearestTranslation(p, p)));
    }

    void bitmapSpriteTreatsTheFirstStoredPixelAsTransparent()
    {
        QList<QRgb> table(256, qRgb(0, 0, 0));
        table[0] = qRgb(255, 0, 255);
        table[1] = qRgb(0, 255, 0);
        QImage img = indexedImage(4, 2, table, 1);
        img.setPixel(0, 0, 0);
        img.setPixel(1, 0, 0);
        Bitmap bmp;
        bmp.image = img;
        bmp.keyIndex = 0;
        const SpritePtr s = makeBitmapSprite(bmp, paletteOf(img));
        QCOMPARE(qAlpha(s->image.pixel(0, 0)), 0);
        QCOMPARE(qAlpha(s->image.pixel(2, 0)), 255);
        QCOMPARE(QColor(s->image.pixel(2, 0)), QColor(0, 255, 0));
        s->pos = QPoint(10, 10);
        QVERIFY(!s->hits(QPoint(10, 10)));
        QVERIFY(s->hits(QPoint(12, 10)));
        QVERIFY(!s->hits(QPoint(14, 10))); // outside
    }

    void bitmapSpriteConvertsToTheScreenPalette()
    {
        QList<QRgb> own(256, qRgb(0, 0, 0));
        own[0] = qRgb(255, 0, 255);
        own[5] = qRgb(250, 0, 0);
        QImage img = indexedImage(2, 1, own, 5);
        img.setPixel(0, 0, 0);
        Bitmap bmp{img, 0};
        Palette screen = blackPalette();
        screen[0] = qRgb(255, 0, 255);
        screen[9] = qRgb(255, 0, 0);
        const SpritePtr s = makeBitmapSprite(bmp, screen);
        QCOMPARE(qAlpha(s->image.pixel(0, 0)), 0);
        QCOMPARE(QColor(s->image.pixel(1, 0)), QColor(255, 0, 0)); // nearest screen colour
    }

    void backgroundsAreOpaque()
    {
        QList<QRgb> table(256, qRgb(0, 0, 0));
        table[0] = qRgb(1, 2, 3);
        const SpritePtr bg = makeBackground(indexedImage(8, 8, table, 0));
        QCOMPARE(qAlpha(bg->image.pixel(3, 3)), 255);
        QVERIFY(bg->hits(QPoint(3, 3)));
    }

    void stagesStackByZThenInsertionOrder()
    {
        auto make = [](QRgb colour, int z) {
            auto s = std::make_shared<Sprite>();
            s->image = QImage(4, 4, QImage::Format_ARGB32_Premultiplied);
            s->image.fill(colour);
            s->source = s->image.rect();
            s->z = z;
            return s;
        };
        Stage stage;
        const SpritePtr red = make(qRgb(255, 0, 0), 100);
        const SpritePtr green = make(qRgb(0, 255, 0), 100);
        const SpritePtr blue = make(qRgb(0, 0, 255), 20);
        stage.add(red);
        stage.add(green); // same z, added later: on top
        stage.add(blue);  // lower z: below both
        QImage out = stage.render();
        QCOMPARE(QColor(out.pixel(1, 1)), QColor(0, 255, 0));
        QCOMPARE(stage.hitTest(QPoint(1, 1)), green);
        green->visible = false;
        QCOMPARE(QColor(stage.render().pixel(1, 1)), QColor(255, 0, 0));
        QCOMPARE(QColor(out.pixel(100, 100)), QColor(Qt::black));
        QVERIFY(!stage.hitTest(QPoint(100, 100)));
        stage.remove(red);
        QCOMPARE(QColor(stage.render().pixel(1, 1)), QColor(0, 0, 255));
    }

    void framesOfAStrip()
    {
        QList<QRgb> table(256, qRgb(0, 0, 0));
        table[1] = qRgb(255, 255, 255);
        QImage img = indexedImage(3, 8, table, 0);
        for (int x = 0; x < 3; ++x)
            for (int y = 2; y < 4; ++y)
                img.setPixel(x, y, 1);
        Bitmap bmp{img, 0};
        SpritePtr s = makeBitmapSprite(bmp, paletteOf(img), false);
        s->source = QRect(0, 0, 3, 2);
        s->pos = QPoint(5, 5);
        QCOMPARE(QColor(s->image.pixel(0, 0)), QColor(0, 0, 0));
        s->setFrame(1, 2);
        QCOMPARE(s->source, QRect(0, 2, 3, 2));
        Stage stage;
        stage.add(s);
        QCOMPARE(QColor(stage.render().pixel(5, 5)), QColor(255, 255, 255));
    }

    void remappedFramesSkipRawIndexZero()
    {
        QList<QRgb> own(256, qRgb(0, 0, 0));
        own[1] = qRgb(0, 200, 0);
        QImage frame = indexedImage(2, 1, own, 1);
        frame.setPixel(0, 0, 0);
        Palette screen = blackPalette();
        screen[50] = qRgb(0, 201, 0);
        const Translation t = nearestTranslation(paletteOf(own), screen);
        const QImage out = remapFrame(frame, t, screen);
        QCOMPARE(qAlpha(out.pixel(0, 0)), 0);
        QCOMPARE(QColor(out.pixel(1, 0)), QColor(0, 201, 0));
    }

    void paletteChangesBumpTheVersion()
    {
        Stage stage;
        const int v = stage.paletteVersion();
        Palette p = blackPalette();
        p[1] = qRgb(1, 1, 1);
        stage.setPalette(p);
        QCOMPARE(stage.paletteVersion(), v + 1);
        QCOMPARE(stage.palette()[1], qRgb(1, 1, 1));
    }
};

QTEST_GUILESS_MAIN(TestStage)
#include "tst_stage.moc"
