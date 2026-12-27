#include <QtTest>
#include "FrameGen.h"
#include "FsrFg.h"
#include "LiveFlow.h"
#include <QPainter>
#include <QRandomGenerator>

class TestFlowMfg : public QObject {
    Q_OBJECT
    VkCompute vk; bool ok = false;
    // Runs one pair (prev, cur) and returns the frame at t.
    QImage frameAt(const QImage &prev, const QImage &cur, float t) {
        FlowEstimator est; FrameSynth mfg;
        if (!est.init(vk) || !est.resize(prev.size()) || !mfg.init(vk) || !mfg.resize(prev.size())) return {};
        VkTexture tp, tc, mv, out;
        vk.upload(prev, tp); vk.upload(cur, tc);
        vk.createTexture(mv, prev.size(), VK_FORMAT_R16G16_SFLOAT);
        vk.createTexture(out, prev.size(), VK_FORMAT_R8G8B8A8_UNORM);
        // the first pair starts the history (accumulate -1), the second carries it, as in FrameGen
        for (float acc : {-1.0f, 1.0f})
            vk.runOnce([&](VkCommandBuffer cb) {
                est.run(cb, tp, tc, mv);
                mfg.preparePair(cb, tp, tc, mv, est.reverse(), acc);
            });
        vk.runOnce([&](VkCommandBuffer cb) { mfg.makeFrame(cb, t, out); });
        const QImage r = vk.download(out);
        for (VkTexture *x : {&tp, &tc, &mv, &out}) vk.destroyTexture(*x);
        return r;
    }
    static QImage square(int x) {
        QImage img(256, 128, QImage::Format_RGBA8888); img.fill(QColor(128, 128, 128));
        QPainter(&img).fillRect(x, 48, 32, 32, Qt::white);
        return img;
    }
    static double meanDiff(const QImage &a, const QImage &b, QRect r) {
        double s = 0;
        for (int y = r.top(); y <= r.bottom(); y++)
            for (int x = r.left(); x <= r.right(); x++) {
                const QColor p = a.pixelColor(x, y), q = b.pixelColor(x, y);
                s += (qAbs(p.red() - q.red()) + qAbs(p.green() - q.green()) + qAbs(p.blue() - q.blue())) / 3.0;
            }
        return s / (r.width() * r.height());
    }
private slots:
    void initTestCase() { QString e; ok = vk.init(&e); if (!ok) QSKIP(qPrintable(e)); }
    void midpointSquare() {
        const QImage mid = frameAt(square(50), square(82), 0.5f);
        QVERIFY(!mid.isNull());
        double sx = 0, n = 0;
        for (int y = 0; y < mid.height(); y++)
            for (int x = 0; x < mid.width(); x++)
                if (mid.pixelColor(x, y).red() > 200) { sx += x + .5; n++; }
        QVERIFY(n > 0);
        const double cx = sx / n;
        QVERIFY2(qAbs(cx - (66 + 16)) <= 2, qPrintable(QString("centroid %1 (%2 px)").arg(cx).arg(n)));
    }
    void staticHud() {
        // a moving textured background under a fixed white block
        QImage base(256 + 16, 128, QImage::Format_RGBA8888);
        QRandomGenerator rng(5);
        QImage small(base.width() / 4, base.height() / 4, QImage::Format_RGBA8888);
        for (int y = 0; y < small.height(); y++) for (int x = 0; x < small.width(); x++) { int v = int(rng.bounded(200)); small.setPixelColor(x, y, QColor(v, v / 2, 200 - v)); }
        base = small.scaled(base.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const QRect hud(100, 40, 48, 24);
        QImage prev = base.copy(0, 0, 256, 128), cur = base.copy(8, 0, 256, 128);
        QPainter(&prev).fillRect(hud, Qt::white); QPainter(&cur).fillRect(hud, Qt::white);
        const QImage mid = frameAt(prev, cur, 0.5f);
        QVERIFY(!mid.isNull());
        const double d = meanDiff(mid, prev, hud.adjusted(4, 4, -4, -4));
        QVERIFY2(d < 4, qPrintable(QString("hud mean diff %1").arg(d)));
    }
    void frameGenHistory() {
        FrameGen g; QVERIFY(g.init(vk));
        QCOMPARE(g.generate(square(50), 1, 1 / 30.0, false).size(), 0); // no previous frame
        QCOMPARE(g.generate(square(66), 1, 1 / 30.0, false).size(), 0); // the pair that starts the history draws nothing
        const QList<QImage> f = g.generate(square(82), 2, 1 / 30.0, false);
        QCOMPARE(f.size(), 2);
        QCOMPARE(f[0].size(), QSize(256, 128));
        QCOMPARE(g.generate(square(98), 2, 1 / 30.0, true).size(), 0); // reset (scene cut) starts it over
    }
    void multiplierCappedOnEveryStart() { // FSR does x2 only; the generator outlives a stop, the cap must too
        { FsrFg f; QString why; if (!f.init(vk, &why)) QSKIP(qPrintable("no FSR here: " + why)); } // needs an NVIDIA card
        LiveFlow lf; lf.setFrameGenEngine("fsr");
        for (int start = 0; start < 2; start++) {
            lf.setFrameGen(true, 4); lf.attachGpu(vk);
            QCOMPARE(lf.frameGenMultiplier(), 2);
        }
        lf.setFrameGenEngine("flow"); lf.setFrameGen(true, 4); lf.attachGpu(vk);
        QCOMPARE(lf.frameGenMultiplier(), 4); // and another generator is not held to it
    }
    void smallFastOverStill() {
        // Something small and fast over a background that has stood still for a while: it must be at
        // the place between in the generated frame, not hidden by the pixels kept as still.
        QImage bg(320, 180, QImage::Format_RGBA8888);
        QRandomGenerator rng(7);
        { QImage n(40, 23, QImage::Format_RGBA8888); for (int y = 0; y < 23; y++) for (int x = 0; x < 40; x++) n.setPixelColor(x, y, QColor(rng.bounded(40, 200), rng.bounded(40, 200), rng.bounded(40, 200)));
          bg = n.scaled(bg.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888); }
        auto at = [&](double i) { QImage f = bg; QPainter(&f).fillRect(QRectF(30 + 20 * i, 80, 12, 12), Qt::red); return f; };
        FrameGen g; QVERIFY(g.init(vk));
        QList<QImage> out;
        for (int i = 0; i < 7; i++) out = g.generate(at(i), 1, 1 / 30.0, false);
        QCOMPARE(out.size(), 1);
        const QImage mid = out[0].convertToFormat(QImage::Format_RGBA8888);
        const double d = meanDiff(mid, at(5.5), QRect(30 + 110, 80, 12, 12));
        QVERIFY2(d < 25, qPrintable(QString("object box mean diff %1").arg(d)));
    }
    void tEndpoints() {
        const QImage a = square(50), b = square(82);
        const double d0 = meanDiff(frameAt(a, b, 0.0f), a, a.rect()), d1 = meanDiff(frameAt(a, b, 1.0f), b, b.rect());
        QVERIFY2(d0 < 2 && d1 < 2, qPrintable(QString("t=0 %1, t=1 %2").arg(d0).arg(d1)));
    }
};
QTEST_MAIN(TestFlowMfg)
#include "test_flowmfg.moc"
